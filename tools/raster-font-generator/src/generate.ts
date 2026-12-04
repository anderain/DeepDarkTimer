import { existsSync, writeFileSync } from 'node:fs';
import path from 'node:path';

import { createCanvas, GlobalFonts } from '@napi-rs/canvas';

const FONT_FILE = 'fusion-pixel-12px-proportional-zh_hans.ttf';
const FONT_URL =
  'https://github.com/TakWolf/fusion-pixel-font/releases';
const FONT_FAMILY = 'FusionPixel';
const FONT_SIZE = 12;
const BASELINE = 10;
const GLYPH_HEIGHT = 12;

const ASCII_FIRST = 0x20;
const ASCII_LAST = 0x7e;

/* First-occurrence order is preserved; duplicates are removed.
 * Append new characters at the end so existing glyph indices stay stable. */
const CHS_SAMPLE =
  '显影停显定影水洗促进开始暂停继续下一步重置返回方案添加关机上页无卡编辑设冲罐动画摇提示音结束新建配胶片液保存失败分钟秒';

/* Stable C identifiers for the generated glyph index enum.  Every unique
 * character in CHS_SAMPLE must be listed here, otherwise generation fails. */
const GLYPH_IDS: Record<string, string> = {
  显: 'XIAN',
  影: 'YING',
  停: 'TING',
  定: 'DING',
  水: 'SHUI',
  洗: 'XI',
  促: 'CU',
  进: 'JIN',
  开: 'KAI',
  始: 'SHI',
  暂: 'ZAN',
  继: 'JI',
  续: 'XU',
  下: 'XIA',
  一: 'YI',
  步: 'BU',
  重: 'ZHONG',
  置: 'ZHI',
  返: 'FAN',
  回: 'HUI',
  方: 'FANG',
  案: 'AN',
  添: 'TIAN',
  加: 'JIA',
  关: 'GUAN',
  机: 'JI2',
  上: 'SHANG',
  页: 'YE',
  无: 'WU',
  卡: 'KA',
  编: 'BIAN',
  辑: 'JI3',
  设: 'SHE',
  冲: 'CHONG',
  罐: 'GUAN2',
  动: 'DONG',
  画: 'HUA',
  摇: 'YAO',
  提: 'TI',
  示: 'SHI2',
  音: 'YIN',
  结: 'JIE',
  束: 'SHU',
  新: 'XIN',
  建: 'JIAN',
  配: 'PEI',
  胶: 'JIAO',
  片: 'PIAN',
  液: 'YE2',
  保: 'BAO',
  存: 'CUN',
  失: 'SHI3',
  败: 'BAI',
  分: 'FEN',
  钟: 'ZHONG2',
  秒: 'MIAO',
};

interface Glyph {
  width: number;
  data: number[];
}

function parseArgs(): { font: string; out: string } {
  let font = path.resolve(process.cwd(), FONT_FILE);
  let out = path.resolve(process.cwd(), '../../app/fusion_font.h');

  for (let i = 2; i < process.argv.length; i++) {
    const arg = process.argv[i];
    if (arg === '--font' && i + 1 < process.argv.length) {
      font = path.resolve(process.argv[++i]);
    } else if (arg === '--out' && i + 1 < process.argv.length) {
      out = path.resolve(process.argv[++i]);
    } else if (arg === '--help' || arg === '-h') {
      console.log('Usage: npm run generate -- [--font <ttf>] [--out <header>]');
      process.exit(0);
    } else {
      throw new Error(`unknown argument: ${arg}`);
    }
  }

  return { font, out };
}

function renderGlyph(ch: string, width: number): Glyph {
  const w = Math.max(1, width);
  const canvas = createCanvas(w, GLYPH_HEIGHT);
  const ctx = canvas.getContext('2d');

  ctx.font = `${FONT_SIZE}px ${FONT_FAMILY}`;
  ctx.textAlign = 'left';
  ctx.textBaseline = 'alphabetic';
  ctx.fillStyle = '#000';
  ctx.fillText(ch, 0, BASELINE);

  const pixels = ctx.getImageData(0, 0, w, GLYPH_HEIGHT).data;
  const stride = Math.ceil(w / 8);
  const data = new Array<number>(stride * GLYPH_HEIGHT).fill(0);

  for (let row = 0; row < GLYPH_HEIGHT; row++) {
    for (let col = 0; col < w; col++) {
      const alpha = pixels[(row * w + col) * 4 + 3];
      if (alpha >= 128) {
        data[row * stride + (col >> 3)] |= 0x80 >> (col & 7);
      }
    }
  }

  return { width: w, data };
}

function formatIntArray(values: number[], perLine = 16): string {
  const lines: string[] = [];
  for (let i = 0; i < values.length; i += perLine) {
    lines.push('    ' + values.slice(i, i + perLine).join(', ') + ',');
  }
  return lines.join('\n');
}

function formatByteArray(values: number[], perLine = 16): string {
  const lines: string[] = [];
  for (let i = 0; i < values.length; i += perLine) {
    const chunk = values
      .slice(i, i + perLine)
      .map((v) => '0x' + v.toString(16).padStart(2, '0'))
      .join(', ');
    lines.push('    ' + chunk + ',');
  }
  return lines.join('\n');
}

function formatCodepointArray(values: number[], perLine = 8): string {
  const lines: string[] = [];
  for (let i = 0; i < values.length; i += perLine) {
    const chunk = values
      .slice(i, i + perLine)
      .map((v) => '0x' + v.toString(16).toUpperCase().padStart(4, '0'))
      .join(', ');
    lines.push('    ' + chunk + ',');
  }
  return lines.join('\n');
}

function main(): void {
  const { font, out } = parseArgs();

  if (!existsSync(font)) {
    throw new Error(
      `font not found: ${font}\n` +
        `Download it from ${FONT_URL} and place it in this directory.`,
    );
  }

  GlobalFonts.registerFromPath(font, FONT_FAMILY);

  const measureCtx = createCanvas(8, GLYPH_HEIGHT).getContext('2d');
  measureCtx.font = `${FONT_SIZE}px ${FONT_FAMILY}`;

  const engWidths: number[] = [];
  const engData: number[] = [];

  for (let cp = ASCII_FIRST; cp <= ASCII_LAST; cp++) {
    const ch = String.fromCharCode(cp);
    const width = Math.max(1, Math.round(measureCtx.measureText(ch).width));
    const glyph = renderGlyph(ch, width);
    engWidths.push(glyph.width);
    engData.push(...glyph.data);
  }

  const chsChars = Array.from(new Set(Array.from(CHS_SAMPLE)));
  const chsData: number[] = [];
  const chsCodepoints: number[] = [];

  for (const ch of chsChars) {
    const glyph = renderGlyph(ch, 12);
    chsCodepoints.push(ch.codePointAt(0)!);
    chsData.push(...glyph.data);
  }

  const glyphEntries = chsChars.map((ch, index) => {
    const id = GLYPH_IDS[ch];
    if (!id) {
      throw new Error(`GLYPH_IDS is missing an entry for "${ch}" (index ${index})`);
    }
    return { ch, id, index };
  });

  const usedIds = new Set<string>();
  for (const entry of glyphEntries) {
    if (usedIds.has(entry.id)) {
      throw new Error(`duplicate GLYPH_IDS identifier ${entry.id} for "${entry.ch}"`);
    }
    usedIds.add(entry.id);
  }

  const header = `#pragma once

/*
 * Generated by tools/raster-font-generator.  Do not edit.
 * Run \`npm run generate\` in that directory after replacing the TTF.
 *
 * Include this header only from app/fusion_text.c: the arrays are
 * static, so including it elsewhere duplicates the data.
 *
 * Packing: 1bpp, MSB-first, 12 rows per glyph.
 * English glyphs: width from FUSION_FONT_ENG_WIDTH, stride = ceil(w/8).
 * Chinese glyphs: fixed 12x12, stride = 2 bytes.
 */

#define FUSION_FONT_ENG_FIRST 0x20
#define FUSION_FONT_ENG_LAST  0x7E
#define FUSION_FONT_CHS_COUNT ${chsChars.length}
#define FUSION_FONT_HEIGHT    12

static const int FUSION_FONT_ENG_WIDTH[] = {
${formatIntArray(engWidths)}
};

static const unsigned char FUSION_FONT_ENG[] = {
${formatByteArray(engData)}
};

static const unsigned char FUSION_FONT_CHS[] = {
${formatByteArray(chsData)}
};

static const unsigned int FUSION_FONT_CHS_CODEPOINTS[] = {
${formatCodepointArray(chsCodepoints)}
};
`;

  writeFileSync(out, header, 'utf8');
  console.log(`wrote ${out}`);

  const glyphsOut = path.join(path.dirname(out), 'fusion_glyphs.h');
  const glyphHeader = `#pragma once

/*
 * Generated by tools/raster-font-generator.  Do not edit.
 *
 * Glyph indices for the Chinese glyphs in app/fusion_font.h.  Chinese
 * UI strings are stored as arrays of these ids, so the app never has to
 * parse UTF-8 or search the codepoint table at runtime.
 *
 * Safe to include from more than one .c file: this header holds no data.
 */

enum fusion_glyph_id {
${glyphEntries
  .map((entry) => `    FUSION_G_${entry.id} = ${entry.index}, /* ${entry.ch} */`)
  .join('\n')}
    FUSION_G_COUNT = ${glyphEntries.length}
};
`;

  writeFileSync(glyphsOut, glyphHeader, 'utf8');
  console.log(`wrote ${glyphsOut}`);
  console.log(
    `ascii=${engWidths.length} glyphs, ${engData.length} bytes; ` +
      `chs=${chsChars.length} glyphs (${chsChars.join('')}), ` +
      `${chsData.length} bytes`,
  );
}

main();
