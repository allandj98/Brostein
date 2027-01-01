\set ON_ERROR_STOP on
-- Run as an administrator of a disposable, empty local PostgreSQL 15+ cluster.
-- createdb brostein_qa
-- psql -X -v ON_ERROR_STOP=1 -d brostein_qa -f DRIV-UE-Kilde/Cloud/Test-Together.sql
-- Never connect this script to a Supabase project or a live database.
do $guard$
begin
    if current_database()<>'brostein_qa' or to_regnamespace('auth') is not null or
       to_regnamespace('driv4_private') is not null or
       exists(select from pg_roles where rolname in ('anon','authenticated')) or
       exists(select from pg_tables where schemaname='public')
    then raise exception 'Use a new, disposable brostein_qa database and cluster'; end if;
end $guard$;

create role anon nologin;
create role authenticated nologin;
create schema auth;
create table auth.users (
    id uuid primary key,
    email_confirmed_at timestamptz,
    raw_app_meta_data jsonb not null default '{}',
    raw_user_meta_data jsonb not null default '{}',
    entitled boolean not null default true
);
create function auth.uid() returns uuid language sql stable as $$
    select (nullif(current_setting('request.jwt.claims',true),'')::jsonb->>'sub')::uuid
$$;
create function public.driv_access() returns boolean language sql stable security definer
    set search_path='' as $$select u.entitled from auth.users u where u.id=auth.uid()$$;
grant usage on schema auth to authenticated;

\ir 001_cloud.sql
\ir 002_together.sql

begin;
-- Fictitious identities only. A client-controlled name must not be trusted.
insert into auth.users(id,email_confirmed_at,raw_app_meta_data,raw_user_meta_data,entitled)
values
('00000000-0000-4000-8000-000000000001',now(),'{"brostein_name":"Test Alpha"}','{}',true),
('00000000-0000-4000-8000-000000000002',now(),'{}','{"brostein_name":"Test Alpha"}',true),
('00000000-0000-4000-8000-000000000003',now(),'{"brostein_name":"Test Gamma"}','{}',true),
('00000000-0000-4000-8000-000000000004',null,'{}','{}',true),
('00000000-0000-4000-8000-000000000005',now(),'{}','{}',false);

-- Helpers only exist during the rolled-back transaction.
create function public.qa_identity(i integer) returns void language plpgsql as $$
begin
    perform set_config('request.jwt.claims',jsonb_build_object(
        'sub','00000000-0000-4000-8000-00000000000'||i::text,'role','authenticated')::text,true);
end $$;
create function public.qa_deny(a text,v text) returns void language plpgsql as $$
begin
    perform public.driv4_social(a,v);
    raise exception 'Unexpected successful request for %',a;
exception when insufficient_privilege or invalid_parameter_value or program_limit_exceeded then null;
end $$;
create function public.qa_expect(ok boolean, reason text) returns void language plpgsql as $$
begin
    if ok is not true then raise exception 'Invariant failed: %',reason; end if;
end $$;

set local role anon;
do $test$
begin
    perform public.qa_deny('list','');
    begin
        perform public.driv4_issue('0.5.1.0','windows','tryvann','core');
        raise exception 'Anonymous report accepted';
    exception when insufficient_privilege then null;
    end;
end $test$;
reset role;
set local role authenticated;
do $test$
declare
    a text;
    b text;
    c text;
    data jsonb;
    unused text;
    today date:=(statement_timestamp() at time zone 'Europe/Oslo')::date;
    day_id text:=to_char(today,'YYYY-MM-DD');
begin
    perform public.qa_deny('list','');
    perform public.qa_identity(4);
    perform public.qa_deny('list','');
    perform public.qa_identity(5);
    perform public.qa_deny('list','');
    perform public.qa_identity(1);
    begin
        perform 1 from driv4_private.riders;
        raise exception 'Direct profile read succeeded';
    exception when insufficient_privilege then null;
    end;
    begin
        perform 1 from driv4_private.live_ride;
        raise exception 'Direct room read succeeded';
    exception when insufficient_privilege then null;
    end;
    data:=public.driv4_social('list','');
    a:=data->>'tag';
    perform public.qa_expect(a ~ '^[A-F0-9]{10}$' and data @>
        '{"status":false,"routeVisible":false,"training":false,"allowJoin":false}'::jsonb
        and data->'friends'='[]'::jsonb and data->'incoming'='[]'::jsonb and data->'boards'='[]'::jsonb,
        'private defaults');
    perform public.qa_deny('settings','11111');
    perform public.qa_deny('record','tryvann|600000|'||day_id);
    perform public.qa_deny('request','bad-tag');
    perform public.qa_deny('presence','unlisted|ABCDEFGH');
    perform public.qa_deny('presence','|ABCDEFGH');
    perform public.qa_deny('presence','tryvann|A1CDEFGH');
    perform public.qa_deny('presence','tryvann|ABCDEFGH|extra');
    perform public.qa_deny('unknown','');
    perform public.qa_identity(2);
    b:=public.driv4_social('list','')->>'tag';
    perform public.qa_identity(3);
    c:=public.driv4_social('list','')->>'tag';
    perform public.qa_expect(a<>b and b<>c and a<>c,'unique friend tags');
    perform set_config('qa.alpha',a,true);
    perform set_config('qa.beta',b,true);
    perform public.qa_identity(1);
    perform public.driv4_social('request',b);
    data:=public.driv4_social('request',b);
    perform public.qa_expect(data->'friends'='[]'::jsonb and data->'incoming'='[]'::jsonb,'request deduplication');
    perform public.qa_deny('accept',b);
    perform public.driv4_social('settings','1111');
    perform public.driv4_social('presence','tryvann|ABCDEFGH');
    perform public.qa_identity(2);
    data:=public.driv4_social('request',a);
    perform public.qa_expect(data->'friends'='[]'::jsonb and jsonb_array_length(data->'incoming')=1
        and data#>>'{incoming,0,name}'='Test Alpha' and not (data ? 'code'),'mutual consent required');
    perform public.qa_deny('join',a);
    data:=public.driv4_social('accept',a);
    perform public.qa_expect(jsonb_array_length(data->'friends')=1 and data#>>'{friends,0,tag}'=a
        and data#>>'{friends,0,route}'='tryvann' and data#>>'{friends,0,online}'='true'
        and data#>>'{friends,0,join}'='true' and not (data ? 'code') and data::text not like '%ABCDEFGH%',
        'room code hidden on list and accept');
    data:=public.driv4_social('join',a);
    perform public.qa_expect(data->>'code'='ABCDEFGH','explicit friend join');
    perform public.qa_identity(3);
    perform public.qa_deny('join',a);
    perform public.qa_deny('accept',a);
    perform public.qa_expect(public.driv4_social('list','')->'friends'='[]'::jsonb,'stranger isolation');
    perform public.qa_identity(1);
    data:=public.driv4_social('list','');
    perform public.qa_expect(data#>>'{friends,0,name}'=('Rytter '||right(b,4))
        and data#>>'{friends,0,online}'='false' and data#>>'{friends,0,route}'=''
        and data#>>'{friends,0,join}'='false','ignore impersonation and default private presence');

    -- Consent is required both to submit and to see the shared comparison.
    perform public.qa_deny('record','tryvann|100000|'||day_id);
    perform public.qa_deny('record','calperates|170000|'||day_id);
    perform public.qa_deny('record','tryvann|700000000|'||day_id);
    perform public.qa_deny('record','not-a-course|600000|'||day_id);
    perform public.qa_deny('record','tryvann|600000|'||to_char(today+1,'YYYY-MM-DD'));
    perform public.qa_deny('record','tryvann|600000|2026-13-40');
    perform public.driv4_social('record','tryvann|650000|'||day_id);
    perform public.driv4_social('record','tryvann|600000|'||day_id);
    perform public.driv4_social('record','tryvann|600000|'||day_id);
    perform public.driv4_social('record','tryvann|650000|'||day_id);
    perform public.driv4_social('record','tryvann|530000|'||to_char(today-8,'YYYY-MM-DD'));
    perform public.driv4_social('record','calperates|980000|'||day_id);
    perform public.qa_identity(2);
    perform public.qa_expect(public.driv4_social('list','')->'boards'='[]'::jsonb,'viewer opt-in');
    data:=public.driv4_social('settings','0010');
    perform public.qa_expect(jsonb_array_length(data->'boards')=6 and (data->'boards') @>
        '[{"period":"day","ms":600000,"route":"tryvann","official":false},
          {"period":"week","ms":600000,"route":"tryvann","official":false},
          {"period":"all","ms":530000,"route":"tryvann","official":false},
          {"period":"week","ms":980000,"route":"calperates","official":false}]'::jsonb,
        'daily PB deduplication, Monday week, overall and route separation');
    perform public.qa_identity(3);
    perform public.qa_expect(public.driv4_social('settings','1111')->'boards'='[]'::jsonb,'no nonfriend comparisons');
    -- Repeated valid-shaped guesses do not act as a player directory.
    unused:='0000000000';
    if unused in (a,b,c) then unused:='FFFFFFFFFF'; end if;
    for i in 1..8 loop
        data:=public.driv4_social('request',unused);
        perform public.qa_expect(data->'friends'='[]'::jsonb and data->'incoming'='[]'::jsonb,'no directory');
    end loop;
    perform public.qa_deny('request',unused);

    perform public.qa_identity(1);
    perform public.qa_expect(public.driv4_issue('0.5.1.0','windows','tryvann','core2'),'allowed issue');
    perform public.qa_expect(public.driv4_issue('0.5.1.0','windows','tryvann','core2'),'aggregate issue');
    perform public.qa_expect(public.driv4_issue('0.5.1.0','macos','unknown','unknown'),'unknown enums');
    perform public.qa_expect(not public.driv4_issue('0.5.1.0','windows','tryvann','secret text'),'no free text');
    perform public.qa_expect(not public.driv4_issue('0.5.1.0','windows','ABCDEFGH','core'),'no room code');
    perform public.qa_expect(not public.driv4_issue('0.5.1.0','windows',null,'core'),'no null');
    perform public.qa_expect(not public.driv4_issue('draft','windows','tryvann','core'),'strict version');
end $test$;

reset role;
do $test$
begin
    perform public.qa_expect((select count(*)=3 from driv4_private.shared_bests),'one row per day and course');
    perform public.qa_expect((select count(*)=2 and sum(events)=3 from driv4_private.issue_counts),'aggregated issues only');
    perform public.qa_expect((select count(*)=1 from driv4_private.live_ride),'one live ride');
end $test$;
update driv4_private.live_ride set expires=statement_timestamp()-interval '1 second';
set local role authenticated;
do $test$
declare
    a text:=current_setting('qa.alpha');
    b text:=current_setting('qa.beta');
    data jsonb;
begin
    perform public.qa_identity(2);
    perform public.qa_deny('join',a);
    data:=public.driv4_social('list','');
    perform public.qa_expect(data#>>'{friends,0,online}'='false' and data#>>'{friends,0,route}'=''
        and data#>>'{friends,0,join}'='false','presence TTL');
    perform public.qa_identity(1);
    perform public.driv4_social('settings','1001');
    perform public.driv4_social('presence','tryvann|ABCDEFGH');
    perform public.qa_identity(2);
    data:=public.driv4_social('list','');
    perform public.qa_expect(data#>>'{friends,0,online}'='true' and data#>>'{friends,0,route}'=''
        and data#>>'{friends,0,join}'='false' and data->'boards'='[]'::jsonb,'status only and training revoked');
    perform public.qa_deny('join',a);
    perform public.qa_identity(1);
    perform public.driv4_social('settings','1100');
    perform public.driv4_social('presence','tryvann|ABCDEFGH');
    perform public.qa_identity(2);
    perform public.qa_deny('join',a);
    perform public.qa_identity(1);
    perform public.driv4_social('settings','1111');
    perform public.driv4_social('presence','|');
    perform public.qa_identity(2);
    data:=public.driv4_social('list','');
    perform public.qa_expect(data#>>'{friends,0,online}'='true' and data#>>'{friends,0,route}'=''
        and data#>>'{friends,0,join}'='false','explicit online-only heartbeat');
    perform public.qa_deny('join',a);
    perform public.qa_identity(1);
    perform public.driv4_social('presence','tryvann|');
    perform public.qa_identity(2);
    perform public.qa_deny('join',a);
    perform public.qa_identity(1);
    perform public.driv4_social('presence','tryvann|ABCDEFGH');
    perform public.driv4_social('presence','');
    perform public.qa_identity(2);
    perform public.qa_deny('join',a);
    perform public.qa_identity(1);
    perform public.driv4_social('presence','tryvann|ABCDEFGH');
    data:=public.driv4_social('remove',b);
    perform public.qa_expect(data->'friends'='[]'::jsonb,'remove friend');
    perform public.qa_identity(2);
    perform public.qa_deny('join',a);
    data:=public.driv4_social('list','');
    perform public.qa_expect(data->'friends'='[]'::jsonb and data->'boards'='[]'::jsonb,'removal is mutual');
end $test$;
reset role;
rollback;
\echo PASS friends, consent, role isolation, private room expiry, daily bests and issue allowlists
