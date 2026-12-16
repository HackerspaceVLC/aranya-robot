// Simulador: reproduce en 3D lo que la libreria de verdad hace en cada movimiento.
// Los angulos salen de simulacion.json, que graba test/grabar.sh; aqui solo se dibujan.
const $ = (id) => document.getElementById(id);
const lienzo = $('lienzo'), ctx = lienzo.getContext('2d');
const LADO_X = [1, 1, -1, -1], LADO_Y = [1, -1, -1, 1], RAD = Math.PI / 180;
const COLOR = { suelo: '#2a2f38', sombra: 'rgb(0 0 0 / .35)', cuerpo: '#3a4150', tapa: '#4b5466', cadera: '#9aa1ad', muslo: '#6aa5ff', pierna: '#e6e8ec', frente: '#6aa5ff' };

let datos, mov, poses, cuadro = 0, andando = true, ritmo = 1, antes = 0;
let giro = -0.6, alto = 0.5, centro = [0, 0];

// Donde quedan las articulaciones de una pata, en ejes del cuerpo (mm)
function pata(p, [cadera, muslo, rodilla]) {
  const m = datos.medidas, fi = Math.atan2(LADO_Y[p], LADO_X[p]) + cadera * RAD;
  const dx = Math.cos(fi), dy = Math.sin(fi), a = muslo * RAD, b = (muslo - 90 + rodilla) * RAD;
  const eje = [LADO_X[p] * m.ejeX, LADO_Y[p] * m.ejeY, 0];
  const hombro = [eje[0] + m.cadera * dx, eje[1] + m.cadera * dy, 0];
  const r = m.muslo * Math.cos(a), codo = [hombro[0] + r * dx, hombro[1] + r * dy, m.muslo * Math.sin(a)];
  const s = m.pierna * Math.cos(b), pie = [codo[0] + s * dx, codo[1] + s * dy, codo[2] + m.pierna * Math.sin(b)];
  return [eje, hombro, codo, pie];
}

// El cuerpo se mueve porque los pies apoyados no resbalan: en cada cuadro se busca la posicion
// y el giro del cuerpo que dejan quietos en el suelo los pies que siguen apoyados.
function recorrer(cuadros) {
  let x = 0, y = 0, g = 0, suelo = [null, null, null, null];
  return cuadros.map((c) => {
    const patas = [0, 1, 2, 3].map((p) => pata(p, c.slice(p * 3, p * 3 + 3).map((v) => v / 10)));
    const pies = patas.map((l) => l[3]), bajo = Math.min(...pies.map((f) => f[2]));
    const apoya = pies.map((f) => f[2] < bajo + 1.5);
    const fijos = [0, 1, 2, 3].filter((p) => apoya[p] && suelo[p]);
    if (fijos.length) {
      const media = (l) => l.reduce((t, v) => [t[0] + v[0] / l.length, t[1] + v[1] / l.length], [0, 0]);
      const cf = media(fijos.map((p) => pies[p])), cs = media(fijos.map((p) => suelo[p]));
      if (fijos.length > 1) {
        let sen = 0, cos = 0;
        for (const p of fijos) {
          const ax = pies[p][0] - cf[0], ay = pies[p][1] - cf[1], bx = suelo[p][0] - cs[0], by = suelo[p][1] - cs[1];
          sen += ax * by - ay * bx;
          cos += ax * bx + ay * by;
        }
        g = Math.atan2(sen, cos);
      }
      x = cs[0] - (cf[0] * Math.cos(g) - cf[1] * Math.sin(g));
      y = cs[1] - (cf[0] * Math.sin(g) + cf[1] * Math.cos(g));
    }
    const mundo = ([px, py, pz]) => [x + px * Math.cos(g) - py * Math.sin(g), y + px * Math.sin(g) + py * Math.cos(g), pz - bajo];
    suelo = pies.map((f, p) => (apoya[p] ? mundo(f) : null));
    return { patas: patas.map((l) => l.map(mundo)), mundo, apoya };
  });
}

function elegir(i) {
  mov = datos.movimientos[i];
  poses = recorrer(mov.cuadros);
  cuadro = 0;
  centro = [0, 0];
  $('codigo').textContent = mov.codigo;
  $('linea').max = poses.length - 1;
  for (const b of $('movimientos').children) b.classList.toggle('activa', b.dataset.i == i);
}

// Del mundo (mm) a la pantalla: se gira alrededor del robot y se mira desde arriba en angulo
function proyectar([x, y, z]) {
  const px = x - centro[0], py = y - centro[1];
  const rx = px * Math.cos(giro) - py * Math.sin(giro), ry = px * Math.sin(giro) + py * Math.cos(giro);
  const escala = Math.min(lienzo.clientWidth / 520, lienzo.clientHeight / 330);
  return [lienzo.clientWidth / 2 + rx * escala, lienzo.clientHeight * 0.62 - (ry * Math.sin(alto) + z * Math.cos(alto)) * escala, ry];
}

function trazo(puntos, color, ancho, cerrar) {
  ctx.beginPath();
  puntos.forEach((p, i) => (i ? ctx.lineTo(p[0], p[1]) : ctx.moveTo(p[0], p[1])));
  if (cerrar) { ctx.closePath(); ctx.fillStyle = color; ctx.fill(); }
  else { ctx.strokeStyle = color; ctx.lineWidth = ancho; ctx.lineCap = ctx.lineJoin = 'round'; ctx.stroke(); }
}

function pintar() {
  const dpr = devicePixelRatio || 1, w = lienzo.clientWidth, h = lienzo.clientHeight;
  if (lienzo.width !== w * dpr || lienzo.height !== h * dpr) { lienzo.width = w * dpr; lienzo.height = h * dpr; }
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  ctx.clearRect(0, 0, w, h);
  const pose = poses[Math.floor(cuadro)], m = datos.medidas, escala = Math.min(w / 520, h / 330);
  // La camara sigue al cuerpo con suavidad, asi se ve pasar el suelo
  const c = pose.mundo([0, 0, 0]);
  centro = [centro[0] + (c[0] - centro[0]) * 0.08, centro[1] + (c[1] - centro[1]) * 0.08];

  // Suelo: cuadricula de 50 mm que se desvanece a lo lejos
  const cx = Math.round(centro[0] / 50) * 50, cy = Math.round(centro[1] / 50) * 50;
  for (let i = -8; i <= 8; i++) {
    ctx.globalAlpha = 1 - Math.abs(i) / 9;
    trazo([proyectar([cx + i * 50, cy - 400, 0]), proyectar([cx + i * 50, cy + 400, 0])], COLOR.suelo, 1);
    trazo([proyectar([cx - 400, cy + i * 50, 0]), proyectar([cx + 400, cy + i * 50, 0])], COLOR.suelo, 1);
  }
  ctx.globalAlpha = 1;

  const lx = m.ejeX + 6, ly = m.ejeY + 14;
  const placa = (z) => [[lx, ly], [lx, -ly], [-lx, -ly], [-lx, ly]].map(([x, y]) => pose.mundo([x, y, z]));
  const alSuelo = (p) => proyectar([p[0], p[1], 0]);
  // Sombras
  trazo(placa(0).map(alSuelo), COLOR.sombra, 0, true);
  for (const l of pose.patas) trazo(l.map(alSuelo), COLOR.sombra, 7 * escala);
  // Huella de los pies apoyados
  pose.patas.forEach((l, p) => {
    if (!pose.apoya[p]) return;
    const [x, y] = alSuelo(l[3]);
    ctx.beginPath();
    ctx.ellipse(x, y, 9 * escala, 9 * escala * Math.sin(alto), 0, 0, 7);
    ctx.strokeStyle = COLOR.muslo;
    ctx.lineWidth = 1.5;
    ctx.stroke();
  });

  // De lejos a cerca: patas de atras, cuerpo, patas de delante
  const cosas = pose.patas.map((l) => ({ lejos: proyectar(l[0])[2], pinta: () => {
    const q = l.map(proyectar);
    trazo([q[0], q[1]], COLOR.cadera, 13 * escala);
    trazo([q[1], q[2]], COLOR.muslo, 11 * escala);
    trazo([q[2], q[3]], COLOR.pierna, 7 * escala);
    for (const k of [1, 2]) { ctx.beginPath(); ctx.arc(q[k][0], q[k][1], 4.5 * escala, 0, 7); ctx.fillStyle = '#14161a'; ctx.fill(); }
  } }));
  cosas.push({ lejos: proyectar(pose.mundo([0, 0, 0]))[2], pinta: () => {
    const abajo = placa(-9).map(proyectar), arriba = placa(9).map(proyectar);
    trazo(abajo, COLOR.cuerpo, 0, true);
    for (let i = 0; i < 4; i++) trazo([abajo[i], abajo[(i + 1) % 4], arriba[(i + 1) % 4], arriba[i]], COLOR.cuerpo, 0, true);
    trazo(arriba, COLOR.tapa, 0, true);
    // Flecha hacia delante
    trazo([[0, ly - 6], [-10, ly - 22], [10, ly - 22]].map(([x, y]) => proyectar(pose.mundo([x, y, 9]))), COLOR.frente, 0, true);
  } });
  cosas.sort((a, b) => b.lejos - a.lejos).forEach((k) => k.pinta());
}

function tic(ahora) {
  if (andando && document.activeElement !== $('linea')) {
    cuadro += Math.min(ahora - antes, 100) / datos.cuadro * ritmo;
    if (cuadro >= poses.length) { cuadro = 0; centro = [0, 0]; }
    $('linea').value = Math.floor(cuadro);
  }
  antes = ahora;
  pintar();
  requestAnimationFrame(tic);
}

function pausar(seguir) {
  andando = seguir;
  $('pausa').textContent = andando ? 'Pausa' : 'Seguir';
}

$('pausa').onclick = () => pausar(!andando);
$('ritmo').onchange = () => (ritmo = Number($('ritmo').value));
$('linea').oninput = () => { cuadro = Number($('linea').value); pausar(false); };

// Girar la vista: arrastrando o con las flechas
let agarre = null;
lienzo.onpointerdown = (e) => { agarre = [e.clientX, e.clientY, giro, alto]; lienzo.setPointerCapture(e.pointerId); };
lienzo.onpointerup = () => (agarre = null);
lienzo.onpointermove = (e) => {
  if (!agarre) return;
  giro = agarre[2] + (e.clientX - agarre[0]) * 0.01;
  alto = Math.min(1.45, Math.max(0.12, agarre[3] + (e.clientY - agarre[1]) * 0.008));
};
lienzo.onkeydown = (e) => {
  const paso = { ArrowLeft: [-0.15, 0], ArrowRight: [0.15, 0], ArrowUp: [0, 0.1], ArrowDown: [0, -0.1] }[e.key];
  if (!paso) return;
  e.preventDefault();
  giro += paso[0];
  alto = Math.min(1.45, Math.max(0.12, alto + paso[1]));
};

fetch('simulacion.json').then((r) => r.json()).then((d) => {
  datos = d;
  datos.movimientos.forEach((m, i) => {
    const b = document.createElement('button');
    b.textContent = m.nombre;
    b.dataset.i = i;
    b.onclick = () => { elegir(i); pausar(true); };
    $('movimientos').append(b);
  });
  elegir(0);
  requestAnimationFrame(tic);
});
