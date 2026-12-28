import React, { useEffect, useRef } from 'react';
import * as THREE from 'three';
import { RoomEnvironment } from 'three/examples/jsm/environments/RoomEnvironment.js';

import { createLEDFace, LED_FACE_ASPECT } from './ledFace';

export type VFBRenderCallback = () => Uint8Array;

const PANEL_WIDTH = 1;
const PANEL_HEIGHT = PANEL_WIDTH / LED_FACE_ASPECT;
const PANEL_DEPTH = PANEL_WIDTH / 10;

const FOV_DEG = 30;
const FRAMING_MARGIN = 1.3;

const MAX_TILT_RAD = 0.3;
const TILT_EASE_RATE = 4;

function fitCamera(
  camera: THREE.PerspectiveCamera,
  width: number,
  height: number
) {
  camera.aspect = width / height;

  const halfExtent =
    (Math.max(PANEL_HEIGHT, PANEL_WIDTH / camera.aspect) / 2) * FRAMING_MARGIN;
  camera.position.z =
    halfExtent / Math.tan(THREE.MathUtils.degToRad(FOV_DEG) / 2) +
    PANEL_DEPTH / 2;

  camera.updateProjectionMatrix();
}

export const VFBPanel: React.FC<{ render: VFBRenderCallback }> = ({
  render,
}) => {
  // stash inside ref to avoid resetting effect
  const rendererRef = useRef(render);
  rendererRef.current = render;

  const containerRef = useRef<HTMLDivElement>(null);

  useEffect(() => {
    const container = containerRef.current!;

    const renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true });
    renderer.setPixelRatio(window.devicePixelRatio);
    container.appendChild(renderer.domElement);

    const scene = new THREE.Scene();
    const camera = new THREE.PerspectiveCamera(FOV_DEG, 1, 0.1, 100);

    const pmrem = new THREE.PMREMGenerator(renderer);
    const envMap = pmrem.fromScene(new RoomEnvironment()).texture;
    scene.environment = envMap;
    scene.environmentIntensity = 0.05;

    const keyLight = new THREE.DirectionalLight('#ffffff', 0.8);
    keyLight.position.set(-2, 3, 4);
    scene.add(keyLight);

    const ledFace = createLEDFace();
    const ledTexture = new THREE.CanvasTexture(ledFace.canvas);
    ledTexture.colorSpace = THREE.SRGBColorSpace;
    ledTexture.anisotropy = renderer.capabilities.getMaxAnisotropy();

    const frontMaterial = new THREE.MeshPhysicalMaterial({
      color: '#000000',
      roughness: 0.6,
      clearcoat: 1,
      clearcoatRoughness: 0.05,
      emissive: '#ffffff',
      emissiveMap: ledTexture,
    });
    const shellMaterial = new THREE.MeshPhysicalMaterial({
      color: '#3a3a3a',
      roughness: 0.3,
      clearcoat: 1,
      clearcoatRoughness: 0.1,
    });

    const geometry = new THREE.BoxGeometry(
      PANEL_WIDTH,
      PANEL_HEIGHT,
      PANEL_DEPTH
    );
    // BoxGeometry face order: +x, -x, +y, -y, +z (front), -z
    const panel = new THREE.Mesh(geometry, [
      shellMaterial,
      shellMaterial,
      shellMaterial,
      shellMaterial,
      frontMaterial,
      shellMaterial,
    ]);
    scene.add(panel);

    const resizeObserver = new ResizeObserver(([entry]) => {
      const { width, height } = entry.contentRect;
      renderer.setSize(width, height);
      fitCamera(camera, width, height);
    });
    resizeObserver.observe(container);

    const targetTilt = new THREE.Vector2();
    const onPointerMove = (event: PointerEvent) => {
      targetTilt.set(
        (event.clientX / window.innerWidth) * 2 - 1,
        (event.clientY / window.innerHeight) * 2 - 1
      );
    };
    window.addEventListener('pointermove', onPointerMove);

    const clock = new THREE.Clock();
    renderer.setAnimationLoop(() => {
      ledFace.paint(rendererRef.current());
      ledTexture.needsUpdate = true;

      const ease = 1 - Math.exp(-clock.getDelta() * TILT_EASE_RATE);
      panel.rotation.y +=
        (targetTilt.x * MAX_TILT_RAD - panel.rotation.y) * ease;
      panel.rotation.x +=
        (targetTilt.y * MAX_TILT_RAD - panel.rotation.x) * ease;

      renderer.render(scene, camera);
    });

    return () => {
      renderer.setAnimationLoop(null);
      window.removeEventListener('pointermove', onPointerMove);
      resizeObserver.disconnect();

      geometry.dispose();
      frontMaterial.dispose();
      shellMaterial.dispose();
      ledTexture.dispose();
      envMap.dispose();
      pmrem.dispose();
      renderer.dispose();
      renderer.domElement.remove();
    };
  }, []);

  return <div ref={containerRef} className="flex-1 min-h-0 overflow-hidden" />;
};
