// Simulador: ejecuta codigo de Arduino con la libreria de verdad (aranya.wasm, que sale de
// simulador/compilar.sh) y dibuja en 3D lo que haria el robot.
// shortcut: el codigo se pasa a JavaScript cambiando los tipos por `let`, asi que solo entiende
// C sencillo (variables, for, while, if, funciones). Si hiciera falta mas, un interprete de verdad.

const LADO_X = [1, 1, -1, -1], LADO_Y = [1, -1, -1, 1], RAD = Math.PI / 180;
const TOPE = 180000;      // ms de robot que se simulan como mucho
const GIRO_MAXIMO = 24;   // grados por cuadro: un servo de 9 g no gira mas deprisa (600 grados/s)
const COLOR = { suelo: '#2a2f38', sombra: 'rgb(0 0 0 / .35)', cuerpo: '#3a4150', tapa: '#4b5466', cadera: '#9aa1ad', muslo: '#6aa5ff', pierna: '#e6e8ec', bien: '#6aa5ff', mal: '#e5484d' };
const CONSTANTES = { DELANTERA_DERECHA: 0, TRASERA_DERECHA: 1, TRASERA_IZQUIERDA: 2, DELANTERA_IZQUIERDA: 3, CADERA: 0, MUSLO: 1, RODILLA: 2, A0: 14, A1: 15, A2: 16, A3: 17, A4: 18, A5: 19, A6: 20, A7: 21 };
const TIPO = String.raw`(?:const\s+)?(?:unsigned\s+)?\b(?:int|long|float|double|bool|byte|char|auto|u?int(?:8|16|32)_t|Punto|Angulos)\b`;

export const EJEMPLOS = [
  ['Avanzar', 'robot.avanzar(2);'],
  ['Girar', 'robot.girarIzquierda(90);'],
  ['De lado', 'robot.lateralDerecha(2);'],
  ['Andar en curva', 'robot.caminar(25, 0, 10, 4);  // adelante, derecha, giro, pasos'],
  ['Cuadrado', 'for (int lado = 0; lado < 4; lado++) {\n  robot.avanzar(2);\n  robot.girarIzquierda(90);\n}'],
  ['Saludar', 'robot.saludar(2);'],
  ['Agacharse', 'robot.altura(30);\nrobot.esperar(600);\nrobot.altura(70);\nrobot.esperar(600);\nrobot.altura(50);'],
  ['Bailar', 'for (int i = 0; i < 3; i++) {\n  robot.cuerpo(20, 0, 0);   // derecha, adelante, arriba\n  robot.mover();\n  robot.cuerpo(-20, 0, 0);\n  robot.mover();\n}\nrobot.levantarse();'],
  ['Levantar una pata', 'robot.cuerpo(15, -15, 0);                   // primero aparta el peso\nrobot.mover();\nrobot.pie(DELANTERA_IZQUIERDA, 0, 20, 40);  // y luego sube el pie\nrobot.mover();\nrobot.esperar(800);\nrobot.pie(DELANTERA_IZQUIERDA, -15, 15, 0);\nrobot.mover();\nrobot.levantarse();'],
  ['Se cae', '// Sin apartar antes el peso, el robot se cae hacia la pata que levanta\nrobot.pie(DELANTERA_IZQUIERDA, 0, 0, 40);\nrobot.mover();\nrobot.esperar(1000);\nrobot.levantarse();'],
  ['Programa entero', '#include <Aranya.h>\n\nAranya robot;\n\nvoid setup() {\n  robot.empezar();\n  robot.saludar(1);\n}\n\nvoid loop() {\n  robot.avanzar(1);\n  robot.girarDerecha(45);\n  robot.esperar(500);\n}'],
];

let modulo;

// De C sencillo a JavaScript
function traducir(c) {
  return c
    .replace(/^\s*#.*$/gm, '')
    .replace(/\bAranya\s+\w+\s*;/, '')
    .replace(/\bF\(\s*("(?:[^"\\]|\\.)*")\s*\)/g, '$1')
    .replace(new RegExp(String.raw`(?:\bvoid\b|${TIPO})\s+(\w+)\s*\(([^)]*)\)\s*\{`, 'g'), (_, nombre, args) =>
      `function ${nombre}(${args.split(',').map((a) => a.replace(/\[\d*\]/g, '').trim().split(/[\s*&]+/).pop()).filter((a) => a && a !== 'void').join(', ')}) {`)
    .replace(new RegExp(String.raw`${TIPO}\s+(\w+)\s*\[\d*\]\s*=\s*\{([^}]*)\}`, 'g'), 'let $1 = [$2]')
    .replace(new RegExp(String.raw`${TIPO}\s+(?=[A-Za-z_])`, 'g'), 'let ')
    .replace(/\bfor\s*\(\s*;\s*;\s*\)/g, 'while (true)')
    .replace(/\bwhile\s*\(/g, 'while (__vuelta(), ');
}

// Ejecuta el codigo y devuelve los cuadros: los angulos de los 12 servos cada 40 ms
export async function simular(codigo) {
  // Con la misma version (?v=) con la que se cargo este archivo
  modulo ??= WebAssembly.compileStreaming(fetch(new URL(`aranya.wasm${new URL(import.meta.url).search}`, import.meta.url)));
  const cuadros = [], salida = [], avisos = [];
  let datos, cortado = false, vueltas = 0;
  const { exports: w } = await WebAssembly.instantiate(await modulo, { env: { cuadro() {
    if (datos[13] > TOPE) { cortado = true; throw new Error('tope'); }
    cuadros.push({ a: Array.from(datos.subarray(0, 12)), encendido: !!datos[12] });
  } } });
  w._initialize();
  datos = new Float32Array(w.memory.buffer, w.datosCuadro(), 14);
  const tres = (puntero, nombres) => {
    const v = new Float32Array(w.memory.buffer, puntero, 3);
    return { [nombres[0]]: v[0], [nombres[1]]: v[1], [nombres[2]]: v[2] };
  };
  const ordenes = {
    empezar: () => w.empezar(),
    avanzar: (pasos = 1) => w.avanzar(pasos), retroceder: (pasos = 1) => w.retroceder(pasos),
    lateralDerecha: (pasos = 1) => w.lateralDerecha(pasos), lateralIzquierda: (pasos = 1) => w.lateralIzquierda(pasos),
    girarIzquierda: (grados = 90) => w.girarIzquierda(grados), girarDerecha: (grados = 90) => w.girarDerecha(grados),
    levantarse: () => w.levantarse(), sentarse: () => w.sentarse(), saludar: (veces = 3) => w.saludar(veces),
    velocidad: (v) => w.velocidad(v), altura: (mm) => w.altura(mm), zancadas: (l, s, a) => w.zancadas(l, s, a),
    soltar: () => w.soltar(), esperar: (ms = 0) => w.esperar(ms), descanso: (s) => w.descanso(s),
    caminar: (adelante, derecha, giro, pasos = 1) => w.caminar(adelante, derecha, giro, pasos),
    cuerpo: (x, y, z) => w.cuerpo(x, y, z), pie: (p, x, y, z) => w.pie(p, x, y, z),
    mover: () => !!w.mover(), fueraDeAlcance: () => !!w.fueraDeAlcance(),
    articulacion: (p, cual, grados) => w.articulacion(p, cual, grados), referencia: () => w.referencia(),
    anguloCalibrar: (cual) => w.anguloCalibrar(cual), pines: () => {},
    reposo: (p) => tres(w.reposo(p), 'xyz'), posicion: (p) => tres(w.posicion(p), 'xyz'),
    angulos: (p) => tres(w.angulos(p), ['cadera', 'muslo', 'rodilla']),
  };
  const robot = new Proxy(ordenes, { get(o, nombre) {
    if (nombre in o) return o[nombre];
    throw new Error(/^(servo|ajust|invert|guardar|borrar)/.test(nombre) ? `robot.${nombre}() no se puede probar en el simulador` : `robot.${nombre}() no existe`);
  } });
  // Como en Arduino, los numeros con decimales salen con dos
  const escribir = (v, fin) => { if (salida.length < 300) salida.push((typeof v === 'number' && !Number.isInteger(v) ? v.toFixed(2) : String(v)) + fin); };
  const entorno = {
    robot, ...CONSTANTES,
    Serial: { begin() {}, print: (v) => escribir(v, ''), println: (v = '') => escribir(v, '\n') },
    delay: (ms) => w.pausa(ms), millis: () => w.ahora(),
    __vuelta() { if (++vueltas > 100000) throw new Error('Ese bucle no acaba nunca'); },
  };
  const entero = /\bvoid\s+setup\s*\(/.test(codigo);
  try {
    if (!entero) w.empezar();  // un trozo suelto empieza con el robot ya de pie
    w.preparar();
    if (!entero) w.pausa(400);
    const programa = new Function(...Object.keys(entorno), `"use strict";${traducir(codigo)}
      ;return { setup: typeof setup === 'function' ? setup : null, loop: typeof loop === 'function' ? loop : null };`)(...Object.values(entorno));
    if (entero) {
      programa.setup();
      // loop() se repite unos 20 segundos, o hasta que deja de hacer cosas
      for (let v = 0, t = -1; programa.loop && v < 50 && w.ahora() < 20000 && w.ahora() !== t; v++) { t = w.ahora(); programa.loop(); }
    }
    if (w.fueraDeAlcance()) avisos.push('Algún movimiento pedía algo que las patas no alcanzan.');
    w.pausa(600);
  } catch (e) {
    if (!cortado) return { cuadros, salida: salida.join(''), avisos, medidas: medidas(w), error: e instanceof SyntaxError ? `No entiendo el código: ${e.message}` : e.message };
    avisos.push(`El simulador enseña solo los primeros ${TOPE / 1000} segundos.`);
  }
  return { cuadros, salida: salida.join(''), avisos, medidas: medidas(w) };
}

// Las medidas del robot se le preguntan a la libreria
function medidas(w) {
  const [cadera, muslo, pierna, ejeX, ejeY, panza] = [0, 1, 2, 3, 4, 5].map((i) => w.medida(i));
  return { cadera, muslo, pierna, ejeX, ejeY, panza };
}

// Donde quedan las articulaciones de una pata, en ejes del cuerpo (mm)
function pata(m, p, [cadera, muslo, rodilla]) {
  const fi = Math.atan2(LADO_Y[p], LADO_X[p]) + cadera * RAD, dx = Math.cos(fi), dy = Math.sin(fi);
  const a = muslo * RAD, b = (muslo - 90 + rodilla) * RAD;
  const eje = [LADO_X[p] * m.ejeX, LADO_Y[p] * m.ejeY, 0];
  const hombro = [eje[0] + m.cadera * dx, eje[1] + m.cadera * dy, 0];
  const r = m.muslo * Math.cos(a), codo = [hombro[0] + r * dx, hombro[1] + r * dy, m.muslo * Math.sin(a)];
  const s = m.pierna * Math.cos(b), pie = [codo[0] + s * dx, codo[1] + s * dy, codo[2] + m.pierna * Math.sin(b)];
  return [eje, hombro, codo, pie];
}

// El cuerpo se mueve porque los pies apoyados no resbalan: en cada cuadro se busca la posicion
// y el giro del cuerpo que dejan quietos en el suelo los pies que siguen apoyados.
// De paso se mira si el peso queda dentro de las patas apoyadas: si no, el robot se cae.
function recorrer(cuadros, m) {
  let x = 0, y = 0, g = 0, suelo = [null, null, null, null], antes = null;
  return cuadros.map((c) => {
    // Los servos no saltan de golpe: como mucho GIRO_MAXIMO grados por cuadro
    const ang = antes ? c.a.map((v, i) => antes[i] + Math.max(-GIRO_MAXIMO, Math.min(GIRO_MAXIMO, v - antes[i]))) : c.a;
    antes = ang;
    const patas = [0, 1, 2, 3].map((p) => pata(m, p, ang.slice(p * 3, p * 3 + 3)));
    const pies = patas.map((l) => l[3]), bajo = Math.min(...pies.map((f) => f[2]), -m.panza);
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
    // Copias de este cuadro: x, y, g siguen cambiando en los siguientes y `mundo` se usa al dibujar
    const mx = x, my = y, cos = Math.cos(g), sen = Math.sin(g);
    const mundo = ([px, py, pz]) => [mx + px * cos - py * sen, my + px * sen + py * cos, pz - bajo];
    suelo = pies.map((f, p) => (apoya[p] ? mundo(f) : null));
    // Margen: mm del centro del cuerpo al borde del poligono de apoyo (las patas van en horario)
    const en = [0, 1, 2, 3].filter((p) => apoya[p]).map((p) => pies[p]);
    let margen = en.length < 3 ? -1 : Infinity;
    for (let i = 0; i < en.length && en.length >= 3; i++) {
      const p = en[i], q = en[(i + 1) % en.length], ex = q[0] - p[0], ey = q[1] - p[1];
      margen = Math.min(margen, (ex * p[1] - ey * p[0]) / Math.hypot(ex, ey));
    }
    const tumbado = bajo > -m.panza - 1;  // con la panza en el suelo no hay de donde caerse
    // Con el peso justo en el borde (menos de 2 mm) tambien se cae
    return { patas: patas.map((l) => l.map(mundo)), mundo, apoya, cae: !tumbado && margen < 2, encendido: c.encendido };
  });
}

const PLANTILLA = `
  <div class="sim-ejemplos" role="group" aria-label="Ejemplos"></div>
  <textarea class="sim-codigo" spellcheck="false" autocapitalize="off" autocomplete="off" aria-label="Código del robot"></textarea>
  <div class="sim-mandos">
    <button class="sim-ejecutar" title="Ctrl + Intro">Ejecutar</button>
    <button class="sim-pausa">Pausa</button>
    <input class="sim-linea" type="range" min="0" value="0" aria-label="Momento del movimiento">
    <select class="sim-ritmo" aria-label="Velocidad de la reproducción">
      <option value="0.25">x0,25</option><option value="0.5">x0,5</option><option value="1" selected>x1</option><option value="2">x2</option>
    </select>
  </div>
  <canvas class="sim-lienzo" tabindex="0" role="img" aria-label="Vista en 3D del robot ejecutando el código. Se gira arrastrando o con las flechas."></canvas>
  <p class="sim-estado" aria-live="polite"></p>
  <pre class="sim-salida" hidden></pre>`;

// Monta un simulador dentro de `caja`. Con `ejemplos` añade los botones de EJEMPLOS.
export function montar(caja, codigo, { ejemplos = false } = {}) {
  caja.classList.add('sim');
  caja.innerHTML = PLANTILLA;
  const el = (clase) => caja.querySelector(`.sim-${clase}`);
  const lienzo = el('lienzo'), ctx = lienzo.getContext('2d'), editor = el('codigo');
  let poses = [], m = null, cuadro = 0, andando = false, ritmo = 1, antes = 0, visible = true, pedido = 0;
  let giro = -0.6, alto = 0.5, centro = [0, 0], avisos = [], error = '';

  function proyectar([x, y, z]) {
    const px = x - centro[0], py = y - centro[1];
    const rx = px * Math.cos(giro) - py * Math.sin(giro), ry = px * Math.sin(giro) + py * Math.cos(giro);
    const escala = Math.min(lienzo.clientWidth / 520, lienzo.clientHeight / 330);
    return [lienzo.clientWidth / 2 + rx * escala, lienzo.clientHeight * 0.62 - (ry * Math.sin(alto) + z * Math.cos(alto)) * escala, ry];
  }

  function trazo(puntos, color, ancho) {
    ctx.beginPath();
    puntos.forEach((p, i) => (i ? ctx.lineTo(p[0], p[1]) : ctx.moveTo(p[0], p[1])));
    if (!ancho) { ctx.closePath(); ctx.fillStyle = color; ctx.fill(); }
    else { ctx.strokeStyle = color; ctx.lineWidth = ancho; ctx.lineCap = ctx.lineJoin = 'round'; ctx.stroke(); }
  }

  function pintar() {
    const dpr = devicePixelRatio || 1, w = lienzo.clientWidth, h = lienzo.clientHeight;
    if (lienzo.width !== Math.round(w * dpr) || lienzo.height !== Math.round(h * dpr)) { lienzo.width = Math.round(w * dpr); lienzo.height = Math.round(h * dpr); }
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    ctx.clearRect(0, 0, w, h);
    const pose = poses[Math.min(Math.floor(cuadro), poses.length - 1)];
    if (!pose) return;
    const escala = Math.min(w / 520, h / 330), c = pose.mundo([0, 0, 0]);
    // La camara sigue al cuerpo con suavidad, asi se ve pasar el suelo
    const tira = andando ? 0.08 : 1;
    centro = [centro[0] + (c[0] - centro[0]) * tira, centro[1] + (c[1] - centro[1]) * tira];

    // Suelo: cuadricula de 50 mm que se desvanece a lo lejos
    const cx = Math.round(centro[0] / 50) * 50, cy = Math.round(centro[1] / 50) * 50;
    for (let i = -8; i <= 8; i++) {
      ctx.globalAlpha = 1 - Math.abs(i) / 9;
      trazo([proyectar([cx + i * 50, cy - 400, 0]), proyectar([cx + i * 50, cy + 400, 0])], COLOR.suelo, 1);
      trazo([proyectar([cx - 400, cy + i * 50, 0]), proyectar([cx + 400, cy + i * 50, 0])], COLOR.suelo, 1);
    }
    const alSuelo = (p) => proyectar([p[0], p[1], 0]), tono = pose.cae ? COLOR.mal : COLOR.bien;
    // Poligono de apoyo: el peso (el punto) tiene que quedar dentro
    const apoyados = pose.patas.filter((_, p) => pose.apoya[p]).map((l) => alSuelo(l[3]));
    ctx.globalAlpha = 0.13;
    if (apoyados.length > 2) trazo(apoyados, tono, 0);
    ctx.globalAlpha = 1;
    const lx = m.ejeX + 6, ly = m.ejeY + 14;
    const placa = (z) => [[lx, ly], [lx, -ly], [-lx, -ly], [-lx, ly]].map(([x, y]) => pose.mundo([x, y, z]));
    trazo(placa(0).map(alSuelo), COLOR.sombra, 0);
    for (const l of pose.patas) trazo(l.map(alSuelo), COLOR.sombra, 7 * escala);
    for (const [x, y] of apoyados) {
      ctx.beginPath();
      ctx.ellipse(x, y, 9 * escala, 9 * escala * Math.sin(alto), 0, 0, 7);
      ctx.strokeStyle = tono;
      ctx.lineWidth = 1.5;
      ctx.stroke();
    }
    const [px, py] = alSuelo(c);
    ctx.beginPath();
    ctx.ellipse(px, py, 4 * escala, 4 * escala * Math.sin(alto), 0, 0, 7);
    ctx.fillStyle = tono;
    ctx.fill();

    // De lejos a cerca: patas de atras, cuerpo, patas de delante
    const cosas = pose.patas.map((l) => ({ lejos: proyectar(l[0])[2], pinta() {
      const q = l.map(proyectar);
      trazo([q[0], q[1]], COLOR.cadera, 13 * escala);
      trazo([q[1], q[2]], COLOR.muslo, 11 * escala);
      trazo([q[2], q[3]], COLOR.pierna, 7 * escala);
      for (const k of [1, 2]) { ctx.beginPath(); ctx.arc(q[k][0], q[k][1], 4.5 * escala, 0, 7); ctx.fillStyle = '#14161a'; ctx.fill(); }
    } }));
    cosas.push({ lejos: proyectar(c)[2], pinta() {
      const abajo = placa(-9).map(proyectar), arriba = placa(9).map(proyectar);
      trazo(abajo, COLOR.cuerpo, 0);
      for (let i = 0; i < 4; i++) trazo([abajo[i], abajo[(i + 1) % 4], arriba[(i + 1) % 4], arriba[i]], COLOR.cuerpo, 0);
      trazo(arriba, pose.encendido ? COLOR.tapa : COLOR.cuerpo, 0);
      // Flecha hacia delante
      trazo([[0, ly - 6], [-10, ly - 22], [10, ly - 22]].map(([x, y]) => proyectar(pose.mundo([x, y, 9]))), COLOR.bien, 0);
    } });
    cosas.sort((a, b) => b.lejos - a.lejos).forEach((k) => k.pinta());
    contar(pose);
  }

  function contar(pose) {
    const texto = error || (pose.cae ? 'Aquí el robot se caería: el peso queda fuera de las patas apoyadas.'
      : [...avisos, pose.encendido ? '' : 'Servos apagados.'].filter(Boolean).join(' '));
    if (el('estado').textContent !== texto) el('estado').textContent = texto;
    el('estado').classList.toggle('mal', !!error || pose.cae);
  }

  // Solo se anima mientras esta reproduciendo y a la vista: parado no gasta nada
  function tic(ahora) {
    pedido = 0;
    if (andando) {
      cuadro += Math.min(ahora - antes, 100) / 40 * ritmo;
      if (cuadro >= poses.length - 1) { cuadro = poses.length - 1; reproducir(false); }
      el('linea').value = Math.floor(cuadro);
    }
    antes = ahora;
    pintar();
    if (andando && visible) pedir();
  }
  const pedir = () => (pedido ||= requestAnimationFrame(tic));

  function reproducir(seguir) {
    if (seguir && cuadro >= poses.length - 1) { cuadro = 0; centro = [0, 0]; }
    andando = seguir && poses.length > 1;
    antes = performance.now();
    el('pausa').textContent = andando ? 'Pausa' : cuadro >= poses.length - 1 ? 'Repetir' : 'Seguir';
    pedir();
  }

  async function ejecutar() {
    el('ejecutar').disabled = true;
    let r;
    try { r = await simular(editor.value); } catch (e) { r = { cuadros: [], avisos: [], salida: '', error: `No se pudo cargar el simulador: ${e.message}` }; }
    el('ejecutar').disabled = false;
    m = r.medidas || m;
    error = r.error ? `Error: ${r.error}` : '';
    poses = m ? recorrer(r.cuadros, m) : [];
    avisos = r.avisos;
    const caida = poses.findIndex((p) => p.cae);
    if (caida >= 0) avisos = [`En el segundo ${(caida * 0.04).toFixed(1).replace('.', ',')} el robot se caería.`, ...avisos];
    el('linea').max = Math.max(0, poses.length - 1);
    el('salida').hidden = !r.salida;
    el('salida').textContent = r.salida;
    if (!poses.length) { el('estado').textContent = error; el('estado').classList.add('mal'); }
    cuadro = 0;
    centro = [0, 0];
    reproducir(true);
  }

  function poner(texto) {
    editor.value = texto;
    editor.rows = Math.min(22, Math.max(3, texto.split('\n').length));
  }

  el('ejecutar').onclick = ejecutar;
  el('pausa').onclick = () => reproducir(!andando);
  el('ritmo').onchange = () => (ritmo = Number(el('ritmo').value));
  el('linea').oninput = () => { cuadro = Number(el('linea').value); reproducir(false); };
  editor.oninput = () => (editor.rows = Math.min(22, Math.max(3, editor.value.split('\n').length)));
  editor.onkeydown = (e) => {
    if (e.key === 'Enter' && (e.ctrlKey || e.metaKey)) { e.preventDefault(); ejecutar(); }
    if (e.key === 'Tab' && !e.shiftKey && !e.altKey) { e.preventDefault(); editor.setRangeText('  ', editor.selectionStart, editor.selectionEnd, 'end'); }
  };

  // Girar la vista: arrastrando o con las flechas
  let agarre = null;
  const inclinar = (v) => Math.min(1.45, Math.max(0.12, v));
  lienzo.onpointerdown = (e) => { agarre = [e.clientX, e.clientY, giro, alto]; lienzo.setPointerCapture(e.pointerId); };
  lienzo.onpointerup = lienzo.onpointercancel = () => (agarre = null);
  lienzo.onpointermove = (e) => {
    if (!agarre) return;
    giro = agarre[2] + (e.clientX - agarre[0]) * 0.01;
    alto = inclinar(agarre[3] + (e.clientY - agarre[1]) * 0.008);
    pedir();
  };
  lienzo.onkeydown = (e) => {
    const paso = { ArrowLeft: [-0.15, 0], ArrowRight: [0.15, 0], ArrowUp: [0, 0.1], ArrowDown: [0, -0.1] }[e.key];
    if (!paso) return;
    e.preventDefault();
    giro += paso[0];
    alto = inclinar(alto + paso[1]);
    pedir();
  };
  new IntersectionObserver(([v]) => { visible = v.isIntersecting; if (visible) { antes = performance.now(); pedir(); } }).observe(lienzo);
  new ResizeObserver(pedir).observe(lienzo);

  if (ejemplos) {
    EJEMPLOS.forEach(([nombre, texto], i) => {
      const b = document.createElement('button');
      b.textContent = nombre;
      b.onclick = () => {
        for (const o of el('ejemplos').children) o.classList.toggle('activa', o === b);
        poner(texto);
        ejecutar();
      };
      el('ejemplos').append(b);
      if (i === 0 && !codigo) b.classList.add('activa');
    });
  } else el('ejemplos').remove();
  poner(codigo || EJEMPLOS[0][1]);
  ejecutar();
}
