const WIDTH = 360;
const HEIGHT = 520;
const SCALE = 2;

const MARGIN_X = 20;
const MARGIN_Y = 30;
const PIX_W = 10;
const PIX_H = 10;

const PIX_STRIDE_X = (WIDTH - MARGIN_X * 2 - PIX_W) / 15;
const PIX_STRIDE_Y = (HEIGHT - MARGIN_Y * 2 - PIX_H) / 15;

const fills = [
  '#000000',
  '#1f1f1f', // starts a bit brighter than 1/16th
  '#2f2f2f',
  '#3f3f3f',
  '#4f4f4f',
  '#5f5f5f',
  '#6f6f6f',
  '#7f7f7f',
  '#8f8f8f',
  '#9f9f9f',
  '#afafaf',
  '#bfbfbf',
  '#cfcfcf',
  '#dfdfdf',
  '#efefef',
  '#ffffff',
];

export const LED_FACE_ASPECT = WIDTH / HEIGHT;

export interface LEDFace {
  canvas: HTMLCanvasElement;
  paint(buffer: Uint8Array): void;
}

export function createLEDFace(): LEDFace {
  const canvas = document.createElement('canvas');
  canvas.width = WIDTH * SCALE;
  canvas.height = HEIGHT * SCALE;

  const ctx = canvas.getContext('2d')!;
  ctx.scale(SCALE, SCALE);

  ctx.fillStyle = '#000';
  ctx.fillRect(0, 0, WIDTH, HEIGHT);

  return {
    canvas,
    paint(buffer) {
      if (buffer.length !== 256) {
        throw new Error('expecting 256 byte render buffer');
      }

      // translucent overpaint mimics LED afterglow
      ctx.fillStyle = 'rgba(0,0,0,0.25)';
      ctx.fillRect(0, 0, WIDTH, HEIGHT);

      for (let i = 0; i < 256; i++) {
        const row = i >> 4;
        const col = i & 15;

        ctx.fillStyle = fills[buffer[i] >> 4];
        ctx.fillRect(
          MARGIN_X + col * PIX_STRIDE_X,
          MARGIN_Y + row * PIX_STRIDE_Y,
          PIX_W,
          PIX_H
        );
      }
    },
  };
}
