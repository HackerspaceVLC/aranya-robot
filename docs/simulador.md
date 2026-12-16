# Simulador

Mira lo que hace el robot con cada orden antes de probarla en el de verdad. Elige un movimiento:
debajo del dibujo está el código que lo produce.

<style>
  .sim { display: grid; grid-template-columns: minmax(0, 1fr); gap: 12px; margin: 20px 0; }
  #movimientos, .mandos { display: flex; flex-wrap: wrap; gap: 8px; align-items: center; }
  .sim button, .sim select { font: inherit; font-size: 14px; color: var(--texto); background: #2a2f38; border: 1px solid var(--borde); border-radius: 6px; padding: 6px 12px; cursor: pointer; }
  .sim button:hover, .sim select:hover { border-color: var(--azul); }
  .sim button.activa { background: var(--azul); border-color: var(--azul); color: #0b1220; font-weight: 600; }
  #lienzo { display: block; width: 100%; aspect-ratio: 16 / 10; background: #101216; border: 1px solid var(--borde); border-radius: 10px; cursor: grab; touch-action: none; }
  #lienzo:active { cursor: grabbing; }
  #linea { flex: 1; min-width: 120px; accent-color: var(--azul); }
  #pausa { min-width: 76px; }
  .sim pre { min-height: 52px; }
</style>

<div class="sim">
  <div id="movimientos" role="group" aria-label="Movimientos"></div>
  <canvas id="lienzo" tabindex="0" role="img" aria-label="Vista en 3D del robot haciendo el movimiento elegido. Se gira arrastrando o con las flechas."></canvas>
  <div class="mandos">
    <button id="pausa">Pausa</button>
    <input id="linea" type="range" min="0" value="0" aria-label="Momento del movimiento">
    <select id="ritmo" aria-label="Velocidad de la reproducción">
      <option value="0.25">x0,25</option>
      <option value="0.5">x0,5</option>
      <option value="1" selected>x1</option>
      <option value="2">x2</option>
    </select>
  </div>
  <pre><code id="codigo"></code></pre>
</div>

Arrastra el dibujo, o usa las flechas, para girar la vista. La flecha azul del cuerpo señala
hacia delante y los círculos del suelo marcan los pies que están apoyados.

No es un dibujo hecho a mano: los ángulos de los doce servos los calcula la misma librería que
lleva el robot, ejecutada en el ordenador, y aquí solo se reproducen. Lo que el simulador no
sabe es lo que pasa en el mundo real: que los pies resbalen, que un servo no pueda con el peso
o que la calibración no sea perfecta.

<script type="module" src="simulador.js"></script>
