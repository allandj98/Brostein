-- Apply in an isolated Supabase project with the existing DRIV access function.
-- No grants for real users, policies or writes to the website tables.
begin;
create schema if not exists driv4_private;
revoke all on schema driv4_private from public, anon, authenticated;

create table driv4_private.items (
    owner uuid not null references auth.users(id) on delete cascade,
    name text collate "C" not null check (octet_length(name) between 1 and 180),
    digest text not null check (digest ~ '^[a-f0-9]{64}$'),
    content text not null check (octet_length(content) between 1 and 22000000),
    saved_at timestamptz not null default now(),
    primary key (owner,name)
);
create table driv4_private.roles (
    actor uuid primary key references auth.users(id) on delete cascade,
    permission text not null check(permission in ('admin','editor'))
);
create table driv4_private.reports (
    day date not null,
    kind text not null check(kind in ('sync_retry','route_timeout','update_failed')),
    events bigint not null default 1,
    primary key (day,kind)
);
alter table driv4_private.items enable row level security;
alter table driv4_private.roles enable row level security;
alter table driv4_private.reports enable row level security;
revoke all on all tables in schema driv4_private from public, anon, authenticated;
create policy own_data on driv4_private.items for all
    using (auth.uid() = owner and public.driv_access() is true)
    with check (auth.uid() = owner and public.driv_access() is true);

-- The owner is derived from the verified JWT in every query, including the
-- definer paths that may bypass RLS. No owner argument or direct table access.
create function driv4_private.player() returns uuid language plpgsql stable
security definer set search_path = '' as $$
begin
    if auth.uid() is null or public.driv_access() is not true then
        raise exception 'access denied' using errcode='42501';
    end if;
    return auth.uid();
end $$;
revoke all on function driv4_private.player() from public, anon, authenticated;

create function public.driv4_list(p_after text) returns table(key text,digest text)
language plpgsql security definer stable set search_path = '' as $$
declare uid uuid := driv4_private.player();
begin
    return query select i.name,i.digest from driv4_private.items i
        where i.owner=uid and i.name>p_after collate "C" order by i.name limit 250;
end $$;

create function public.driv4_get(p_key text,p_digest text) returns text
language plpgsql security definer stable set search_path = '' as $$
declare uid uuid := driv4_private.player();
begin
    return (select i.content from driv4_private.items i
        where i.owner=uid and i.name=p_key and i.digest=p_digest);
end $$;

create function public.driv4_put(p_key text,p_digest text,p_data text,p_before text) returns boolean
language plpgsql security definer set search_path = '' as $$
declare uid uuid := driv4_private.player();
begin
    if p_key not in ('rytter.txt','training-v2.txt','diary-ftp.txt','routes-v1.json',
                     'workouts-v1.json','controls-v2.txt','karriere-v1.xml')
       and p_key !~ '^(Treningsdagbok/[a-z0-9-]{1,64}_[a-f0-9]{32}[.](tour|stream|note)|GhostRider/[a-z0-9-]{1,64}-[0-9]{1,9}-[0-9]{1,9}-[01]-[01][.](pb|last))$'
       then raise exception 'unsupported key' using errcode='22023'; end if;
    if p_before is null then
        insert into driv4_private.items(owner,name,digest,content) values(uid,p_key,p_digest,p_data)
        on conflict (owner,name) do nothing;
    else
        update driv4_private.items set digest=p_digest,content=p_data,saved_at=now()
            where owner=uid and name=p_key and digest=p_before;
    end if;
    if found then return true; end if;
    return exists(select 1 from driv4_private.items i
         where i.owner=uid and i.name=p_key and i.digest=p_digest);
end $$;

-- No text fields, device identifiers, crash dump, route or user ID in reports.
create function public.driv4_report(p_kind text) returns void
language plpgsql security definer set search_path = '' as $$
begin
    perform driv4_private.player();
    insert into driv4_private.reports as r(day,kind) values(current_date,p_kind)
    on conflict (day,kind) do update set events=r.events+1;
end $$;

create function public.driv4_console() returns jsonb
language plpgsql security definer stable set search_path = '' as $$
declare uid uuid := driv4_private.player(); rights text;
begin
    select permission into rights from driv4_private.roles where actor=uid;
    if rights is null then raise exception 'access denied' using errcode='42501';end if;
    return jsonb_build_object('role',rights,
        'active',(select count(distinct owner) from driv4_private.items where saved_at>=now()-interval '7 days'),
        'reports',(select coalesce(sum(events),0) from driv4_private.reports where day>=current_date-6));
end $$;

revoke all on function public.driv4_list(text),public.driv4_get(text,text),
    public.driv4_put(text,text,text,text),public.driv4_report(text),public.driv4_console() from public,anon;
grant execute on function public.driv4_list(text),public.driv4_get(text,text),
    public.driv4_put(text,text,text,text),public.driv4_report(text),public.driv4_console() to authenticated;
commit;
