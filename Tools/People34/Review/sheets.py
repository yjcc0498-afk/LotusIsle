"""Build the three review sheets with system Python and Pillow on Windows."""
import json
import os
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


HERE = Path(__file__).resolve().parent
NAMES = {
    'Traveler34': '旅人 · 听荷', 'Tang34': '阿棠', 'Zisu34': '紫苏',
    'Xia34': '阿夏', 'Yan34': '阿砚', 'Lu34': '陆伯',
    'Zhou34': '老周', 'Maple34': '旅人 · 霜枫', 'Moon34': '旅人 · 月白',
}
DETAIL = ['Traveler34', 'Tang34', 'Lu34']


def sheet(path, title, subtitle, columns, cells):
    width, height, label, gap, header = 350, 410, 40, 10, 72
    image = Image.new('RGB', (columns * (width + gap) + gap,
                             header + len(cells) // columns * (height + label + gap)), '#142522')
    draw = ImageDraw.Draw(image)
    fonts = Path(os.environ['WINDIR']) / 'Fonts'
    heading = ImageFont.truetype(str(fonts / 'msyhbd.ttc'), 26)
    body = ImageFont.truetype(str(fonts / 'msyh.ttc'), 18)
    small = ImageFont.truetype(str(fonts / 'msyh.ttc'), 16)
    draw.text((20, header // 2), title, '#f4e7c5', font=heading, anchor='lm')
    draw.text((image.width - 20, header // 2), subtitle, '#bad2c6', font=small, anchor='rm')
    for index, (file, name, caption) in enumerate(cells):
        row, column = divmod(index, columns)
        x = gap + column * (width + gap)
        y = header + row * (height + label + gap)
        with Image.open(file) as render:
            image.paste(render.resize((width, height), Image.Resampling.LANCZOS), (x, y))
        y += height
        draw.rectangle((x, y, x + width - 1, y + label - 1), '#233b36')
        draw.text((x + 12, y + label // 2), NAMES[name], '#f4e7c5', font=body, anchor='lm')
        draw.text((x + width - 12, y + label // 2), caption, '#bad2c6', font=small, anchor='rm')
    image.save(path)


def main(renders):
    previous = HERE.parents[1] / 'PeopleReview'
    verified = json.loads((HERE / 'verified-source.json').read_text(encoding='utf-8'))
    current = json.loads((renders / 'current-source.json').read_text(encoding='utf-8'))
    for name in NAMES:
        if not verified[name]['fbx_surface_matches'] or current[name]['source_sha256'] != verified[name]['source_sha256']:
            raise ValueError(f'{name} source differs from the verified FBX run')

    sheet(HERE / 'AllCharacters.png', '听荷屿 · 人物与衣装', '正面半身像', 3,
          [(renders / f'current-{n}-front.png', n, n) for n in NAMES])
    views = [('full', '正面全身'), ('full-quarter', '斜侧全身'), ('side', '侧面半身')]
    sheet(HERE / 'FullBodyReview.png', '身形与衣摆', '旅人、阿棠与陆伯', 3,
          [(renders / f'current-{n}-{view}.png', n, caption) for n in DETAIL for view, caption in views])
    revisions = [(previous, 'crafted', '精修前'), (renders, 'current', '当前版')]
    sheet(HERE / 'PortraitComparison.png', '面部与领口', '四分之三视角', 2,
          [(folder / f'{tag}-{n}-quarter.png', n, caption) for n in DETAIL for folder, tag, caption in revisions])


if __name__ == '__main__':
    main(Path(sys.argv[1]))
