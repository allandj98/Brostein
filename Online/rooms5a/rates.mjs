// Server-side validation for a single opt-in private room. No submitted
// personal bests are imported. Require the complete sequence of live samples.
export const rates = Object.freeze({
  version:'calperates-1', start:29726, finish:36226, end:74374, loop:true,
});
export const validMs = x => Number.isSafeInteger(x) && x >= Math.floor((rates.finish-rates.start)*1000/35) && x <= 604800000;

export class RatesBoard {
  #rows = new Map();
  reset(rider) { rider.rates = null; }
  sample(rider, point, ms, now) {
    const [m,speed,direction,,watts] = point;
    if (!(Number.isSafeInteger(ms) && ms>=0 && ms<=604800000) ||
        direction!==1 || speed>24.01) return this.reset(rider);
    const a = rider.rates;
    // A live sample on the approach is mandatory. Rejoining after the
    // timing line, pausing or changing modes invalidates this attempt.
    if (m<rates.start) {
      rider.rates = ms===0 ? {m,now,ms,start:null,work:0} : null;
      return;
    }
    if (!a) return;
    const dt=now-a.now, dx=m-a.m;
    if (!(dt>0 && dt<=1500 && dx>=0 && dx<=.035*dt+3) || ms<a.ms ||
      ms-a.ms>dt+450) return this.reset(rider);
    if (a.start===null) {
      if (dx<=0) return;
      a.start=now-dt*((m-rates.start)/dx);
    }
    const wall=now-a.start;
    if (Math.abs(ms-wall)>1800+wall*.025) return this.reset(rider);
    a.work+=watts*dt/1000;
    if (m>=rates.finish) {
      this.reset(rider);
      if (!validMs(ms) || dx<=0 || a.work<=0 ||
          Math.abs(ms-(wall-dt*(m-rates.finish)/dx))>1300+wall*.025) return;
      const prev=this.#rows.get(rider.key);
      if ((!prev && this.#rows.size<4096) || (prev && ms<prev.ms))
        this.#rows.set(rider.key,{ms,id:rider.id,name:rider.name});
      return;
    }
    Object.assign(a,{m,ms,now});
  }
  best(rider) {
    return [...this.#rows.entries()].sort((a,b)=>a[1].ms-b[1].ms || a[1].id-b[1].id)
      .slice(0,4).map(([key,r])=>[r.id,r.ms,Number(key===rider.key),r.name]);
  }
}
