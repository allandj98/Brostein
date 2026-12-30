-- Run via psql only on the isolated test project after 001_cloud.sql.
-- rider_a and rider_b are different, already authorized fictional auth.users.
\set ON_ERROR_STOP 1
begin;
set local role authenticated;
select set_config('drivqa.first', :'rider_a', true);
select set_config('drivqa.second', :'rider_b', true);

do $test$
declare
    a uuid:=current_setting('drivqa.first')::uuid;
    b uuid:=current_setting('drivqa.second')::uuid;
    payload text:='QUJD';
    item text:='Treningsdagbok/tryvann_'||replace(gen_random_uuid()::text,'-','')||'.note';
begin
    if a=b then raise exception 'Two fictional accounts required';end if;
    perform set_config('request.jwt.claims',jsonb_build_object('sub',a,'role','authenticated')::text,true);
    if auth.uid() is distinct from a or public.driv_access() is not true then raise exception 'Check fixture A';end if;
    if not public.driv4_put(item,repeat('a',64),payload,null) then raise exception 'First put failed';end if;
    if not public.driv4_put(item,repeat('a',64),payload,null) then raise exception 'Retry failed';end if;
    begin
        perform public.driv4_console();
        raise exception 'Unexpected console access';
    exception when insufficient_privilege then null;
    end;
    begin
        perform 1 from driv4_private.items;
        raise exception 'Unexpected direct access';
    exception when insufficient_privilege then null;
    end;
    perform set_config('request.jwt.claims',jsonb_build_object('sub',b,'role','authenticated')::text,true);
    if auth.uid() is distinct from b or public.driv_access() is not true then raise exception 'Check fixture B';end if;
    if public.driv4_get(item,repeat('a',64)) is not null then raise exception 'Cross-account read';end if;
    if public.driv4_put(item,repeat('b',64),'REVG',repeat('a',64)) then raise exception 'Cross-account update';end if;
    if not public.driv4_put(item,repeat('b',64),'REVG',null) then raise exception 'Separate namespace failed';end if;
    perform set_config('request.jwt.claims',jsonb_build_object('sub',a,'role','authenticated')::text,true);
    if public.driv4_get(item,repeat('a',64)) is distinct from payload then raise exception 'A changed';end if;
end $test$;
rollback;
