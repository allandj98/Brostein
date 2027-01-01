-- Apply only to an isolated Supabase test project, after 001_cloud.sql.
-- No new accounts, e-mails, production tables or external calls. All data
-- access is mediated by the JWT-bound RPCs. Tags locate peers, never log in.
begin;

create function driv4_private.known_ride(p_id text) returns boolean
language sql immutable strict set search_path = '' as $$
    select p_id in (
        'ghettodromen', 'tryvann', 'kongsveien', 'hamar-gasbu', 'hamar-tangen',
        'torrox-frigiliana', 'torrox-competa', 'torrox-gran-vuelta', 'sorkedalen', 'maridalen',
        'ring3', 'oslo-3-kings', 'oslo-spesial', 'dawn-patrol', 'enebakk', 'kopparen',
        'lysebotn-opp', 'lysebotn-sirdal', 'sirdal-lysebotn', 'rvvblue', 'rvvyellow', 'rvvred',
        'calpecosta', 'calpevall', 'calperates', 'city-crit', 'city-gp', 'city-monument',
        'geir-double', 'geir-orne', 'geir-sky', 'troll-classic', 'troll-fjord', 'troll-grand',
        'fr-champs', 'fr-montmartre', 'fr-grand-final', 'fr-roubaix', 'fr-mons', 'fr-enfer',
        'fr-riviera', 'fr-madone', 'fr-corniches', 'fr-bedoin', 'fr-malaucene', 'fr-sault',
        'fr-huez', 'fr-balcons', 'fr-telegraphe', 'fr-galibier', 'city-crit-extra',
        'city-gp-extra', 'city-monument-extra', 'geir-return', 'troll-short', 'fr-champs-4',
        'fr-grand-seine', 'fr-arenberg', 'fr-riviera-retour', 'fr-madone-monaco',
        'fr-bedoin-retour', 'fr-malaucene-retour', 'fr-sault-retour', 'fr-telegraphe-valloire',
        'fr-telegraphe-galibier', 'fr-galibier-valloire', 'fr-galibier-double'
    );
$$;

create table driv4_private.riders (
    owner uuid primary key references auth.users(id) on delete cascade,
    tag text collate "C" unique not null default upper(left(replace(gen_random_uuid()::text,'-',''),10)) check(tag ~ '^[A-F0-9]{10}$'),
    show_status boolean not null default false,
    show_route boolean not null default false,
    share_training boolean not null default false,
    allow_join boolean not null default false,
    window_start timestamptz not null default statement_timestamp(),
    attempts integer not null default 0
);

-- Only the recipient can accept. A mirrored request cannot accept for them.
create table driv4_private.friends (
    first_id uuid not null references driv4_private.riders(owner) on delete cascade,
    second_id uuid not null references driv4_private.riders(owner) on delete cascade,
    requested_by uuid not null,
    accepted boolean not null default false,
    primary key(first_id, second_id),
    check(first_id < second_id and requested_by in (first_id, second_id))
);
create index friends_second on driv4_private.friends(second_id);

-- A crash discards presence. Old entries are never returned even when idle.
create unlogged table driv4_private.live_ride (
    owner uuid primary key references driv4_private.riders(owner) on delete cascade,
    route text not null check(route='' or driv4_private.known_ride(route)),
    room text not null check(room='' or room ~ '^[A-HJ-NP-Z2-9]{8}$'),
    expires timestamptz not null
);
create index live_expiry on driv4_private.live_ride(expires);

-- This is an opt-in comparison of client-reported bests between friends.
-- The RPC cannot attest a physical power source. Never feed official results.
create table driv4_private.shared_bests (
    owner uuid not null references driv4_private.riders(owner) on delete cascade,
    route text not null check(route in ('tryvann','calperates')),
    ridden date not null,
    ms integer not null check(ms between (case route when 'tryvann' then 158286 else 185715 end) and 604800000),
    primary key(owner,route,ridden)
);

-- Aggregates only. No author, identifier, room code, model string or free text.
create table driv4_private.issue_counts (
    day date not null,
    version text not null check(version='0.5.1.0'),
    platform text not null check(platform in ('windows','macos')),
    route text not null check(route='unknown' or driv4_private.known_ride(route)),
    trainer text not null check(trainer in ('kickr','core','core2','ftms','read','manual','unknown')),
    events bigint not null default 1,
    primary key(day,version,platform,route,trainer)
);

alter table driv4_private.riders enable row level security;
alter table driv4_private.friends enable row level security;
alter table driv4_private.live_ride enable row level security;
alter table driv4_private.shared_bests enable row level security;
alter table driv4_private.issue_counts enable row level security;
revoke all on driv4_private.riders, driv4_private.friends, driv4_private.live_ride,
    driv4_private.shared_bests, driv4_private.issue_counts from public, anon, authenticated;

-- Names may only be provisioned in server-managed app metadata. Never use
-- email, room nicknames or editable raw_user_meta_data as proof of identity.
create view driv4_private.confirmed_riders as
select r.owner, r.tag, r.show_status, r.show_route, r.share_training, r.allow_join,
    case when (u.raw_app_meta_data->>'brostein_name') ~ '^[[:alpha:]][[:alpha:] .-]{0,31}$'
         then btrim(u.raw_app_meta_data->>'brostein_name')
         else 'Rytter '||right(r.tag,4) end as name
from driv4_private.riders r join auth.users u on r.owner=u.id
where u.email_confirmed_at is not null;
revoke all on driv4_private.confirmed_riders from public, anon, authenticated;

create function driv4_private.confirmed_player() returns uuid
language plpgsql stable security definer set search_path = '' as $$
declare actor uuid:=driv4_private.player();
begin
    if not exists(select 1 from auth.users u where u.id=actor and u.email_confirmed_at is not null)
    then raise exception 'access denied' using errcode='42501'; end if;
    return actor;
end $$;
revoke all on function driv4_private.known_ride(text), driv4_private.confirmed_player()
    from public, anon, authenticated;

create function public.driv4_issue(p_version text,p_platform text,p_route text,p_trainer text)
returns boolean language plpgsql security definer set search_path = '' as $$
begin
    perform driv4_private.confirmed_player();
    if (p_version='0.5.1.0' and p_platform in ('windows','macos')
        and (p_route='unknown' or driv4_private.known_ride(p_route))
        and p_trainer in ('kickr','core','core2','ftms','read','manual','unknown')) is not true
    then return false; end if;
    insert into driv4_private.issue_counts as i(day,version,platform,route,trainer)
    values((statement_timestamp() at time zone 'Europe/Oslo')::date,p_version,p_platform,p_route,p_trainer)
    on conflict(day,version,platform,route,trainer) do update set events=i.events+1;
    return true;
end $$;

create function public.driv4_social(p_action text,p_value text)
returns jsonb language plpgsql security definer set search_path = '' as $$
declare
    actor uuid:=driv4_private.confirmed_player();
    stamp timestamptz:=statement_timestamp();
    today date:=(stamp at time zone 'Europe/Oslo')::date;
    monday date:=today-(extract(isodow from today)::integer-1);
    self_row driv4_private.riders%rowtype;
    peer uuid;
    path_id text;
    invitation text;
    observed date;
    millis integer;
    answer jsonb;
begin
    if p_action is null or p_value is null or octet_length(p_value)>96 or
       p_action not in ('list','request','accept','remove','settings','presence','join','record')
    then raise exception 'invalid request' using errcode='22023'; end if;
    insert into driv4_private.riders(owner) values(actor) on conflict(owner) do nothing;
    select * into strict self_row from driv4_private.riders r where r.owner=actor for no key update;
    delete from driv4_private.live_ride l where l.expires<=stamp;

    if p_action in ('request','accept','remove','join') then
        if p_value !~ '^[A-F0-9]{10}$' then raise exception 'invalid tag' using errcode='22023'; end if;
        select r.owner into peer from driv4_private.confirmed_riders r where r.tag=p_value and r.owner<>actor;
        if p_action='request' then
            if self_row.window_start<=stamp-interval '1 minute' then
                self_row.attempts:=0;self_row.window_start:=stamp;
            end if;
            if self_row.attempts>=8 or
               (select count(*) from driv4_private.friends f where f.requested_by=actor and not f.accepted)>=50
            then raise exception 'try later' using errcode='54000'; end if;
            update driv4_private.riders r set window_start=self_row.window_start,attempts=self_row.attempts+1
                where r.owner=actor;
            -- No directory search. Unknown tags produce the same response.
            if peer is not null then
                insert into driv4_private.friends(first_id,second_id,requested_by)
                values(least(actor,peer),greatest(actor,peer),actor) on conflict do nothing;
            end if;
        elsif p_action='accept' then
            update driv4_private.friends f set accepted=true
            where peer is not null and f.first_id=least(actor,peer) and f.second_id=greatest(actor,peer)
                and f.requested_by=peer;
            if not found then raise exception 'unavailable' using errcode='42501'; end if;
        elsif p_action='remove' then
            delete from driv4_private.friends f
            where peer is not null and f.first_id=least(actor,peer) and f.second_id=greatest(actor,peer);
        end if;
    elsif p_action='settings' then
        if p_value !~ '^[01]{4}$' then raise exception 'invalid settings' using errcode='22023'; end if;
        update driv4_private.riders r set
            show_status=substr(p_value,1,1)='1',show_route=substr(p_value,2,1)='1',
            share_training=substr(p_value,3,1)='1',allow_join=substr(p_value,4,1)='1'
            where r.owner=actor returning * into self_row;
        -- A new consent never revives a previously shared invitation.
        delete from driv4_private.live_ride l where l.owner=actor;
    elsif p_action='presence' then
        if p_value='' then
            delete from driv4_private.live_ride l where l.owner=actor;
        else
            path_id:=split_part(p_value,'|',1);
            invitation:=split_part(p_value,'|',2);
            if p_value<>(path_id||'|'||invitation) or
               (path_id='' and invitation<>'') or (path_id<>'' and not driv4_private.known_ride(path_id)) or
               (invitation<>'' and invitation !~ '^[A-HJ-NP-Z2-9]{8}$')
            then raise exception 'invalid presence' using errcode='22023'; end if;
            if self_row.show_status then
                insert into driv4_private.live_ride(owner,route,room,expires)
                values(actor,case when self_row.show_route then path_id else '' end,
                    case when self_row.show_route and self_row.allow_join then invitation else '' end,
                    stamp+interval '90 seconds')
                on conflict(owner) do update set route=excluded.route,room=excluded.room,expires=excluded.expires;
            end if;
        end if;
    elsif p_action='record' then
        if not self_row.share_training then raise exception 'opt in required' using errcode='42501'; end if;
        if p_value !~ '^(tryvann|calperates)[|][1-9][0-9]{5,8}[|][0-9]{4}-[0-9]{2}-[0-9]{2}$'
            then raise exception 'invalid best' using errcode='22023'; end if;
        path_id:=split_part(p_value,'|',1);
        millis:=split_part(p_value,'|',2)::integer;
        begin
            observed:=split_part(p_value,'|',3)::date;
        exception when datetime_field_overflow or invalid_datetime_format then
            raise exception 'invalid day' using errcode='22023';
        end;
        if observed>today or observed<date '1989-12-31' or millis>604800000 or
           millis<(case when path_id='tryvann' then 158286 else 185715 end)
            then raise exception 'invalid best' using errcode='22023'; end if;
        insert into driv4_private.shared_bests as s(owner,route,ridden,ms)
        values(actor,path_id,observed,millis)
        on conflict(owner,route,ridden) do update set ms=excluded.ms where s.ms>excluded.ms;
    elsif p_value<>'' then
        raise exception 'invalid list' using errcode='22023';
    end if;

    with peers as (
        select r.*,f.accepted,f.requested_by
        from driv4_private.friends f join driv4_private.confirmed_riders r
          on r.owner=case when actor=f.first_id then f.second_id else f.first_id end
        where actor in (f.first_id,f.second_id)
    ), visible as (
        select p.owner,p.tag,p.name,p.share_training,l.owner is not null as online,
            case when p.show_route then coalesce(l.route,'') else '' end as route,
            case when p.show_route and p.allow_join then nullif(l.room,'') end as room
        from peers p left join driv4_private.live_ride l
          on l.owner=p.owner and p.show_status and l.expires>stamp
        where p.accepted
    ), team as (
        select v.owner,v.tag,v.name from visible v where v.share_training and self_row.share_training
        union all
        select r.owner,r.tag,r.name from driv4_private.confirmed_riders r
        where r.owner=actor and r.share_training
    ), best as (
        select t.tag,t.name,b.route,w.period,min(b.ms) as ms
        from team t join driv4_private.shared_bests b on b.owner=t.owner
        cross join (values ('day',today),('week',monday),('all',date '1989-12-31')) as w(period,since_day)
        where b.ridden between w.since_day and today
        group by t.tag,t.name,b.route,w.period
    ), ranked as (
        select b.*,row_number() over(partition by b.route,b.period order by b.ms,b.tag) as ranking from best b
    )
    select jsonb_build_object('tag',self_row.tag,'status',self_row.show_status,'routeVisible',self_row.show_route,
        'training',self_row.share_training,'allowJoin',self_row.allow_join,
        'friends',coalesce((select jsonb_agg(jsonb_build_object('tag',v.tag,'name',v.name,
            'online',v.online,'route',v.route,'join',v.room is not null,'training',v.share_training) order by v.tag)
            from visible v),'[]'::jsonb),
        'incoming',coalesce((select jsonb_agg(jsonb_build_object('tag',p.tag,'name',p.name) order by p.tag)
            from peers p where not p.accepted and p.requested_by<>actor),'[]'::jsonb),
        'boards',coalesce((select jsonb_agg(jsonb_build_object('tag',b.tag,'name',b.name,
            'route',b.route,'period',b.period,'ms',b.ms,'official',false) order by b.route,b.period,b.ranking)
            from ranked b where b.ranking<=10),'[]'::jsonb)),
        (select v.room from visible v where p_action='join' and v.owner=peer)
    into answer,invitation;
    if p_action='join' then
        if invitation is null then raise exception 'unavailable' using errcode='42501'; end if;
        answer:=answer || jsonb_build_object('code',invitation);
    end if;
    return answer;
end $$;

revoke all on function public.driv4_social(text,text),public.driv4_issue(text,text,text,text)
    from public,anon;
grant execute on function public.driv4_social(text,text),public.driv4_issue(text,text,text,text)
    to authenticated;
commit;
