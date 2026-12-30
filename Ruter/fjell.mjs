// The two mountain previews must use the web client's road and warm-up geometry.
import { buildClimbs } from '../Web/mountains/routes.mjs';

const climbs = {};
for (const {id, name, points, alpine} of buildClimbs()) {
  const last = points.length - 1;
  let gain = 0;
  for (let i = 1; i <= last; ++i) gain += Math.max(0, points[i][2] - points[i - 1][2]);
  const line = Array.from({length: 180}, (_, i) => {
    const [n, e, z] = points[Math.round(last * i / 179)];
    return [Math.round(e), Math.round(n), Math.round(z * 10) / 10];
  });
  climbs[id] = {title: name, distance_m: 2 * last, ascent_m: Math.round(gain),
                warmup_m: alpine.warmup, line};
}
process.stdout.write(JSON.stringify(climbs));
