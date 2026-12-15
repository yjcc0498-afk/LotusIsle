"""Build an offline gallery. Use --version 36 for V3.6."""
import argparse
from html import escape
import json
import os
from pathlib import Path
from struct import unpack
from urllib.parse import quote


LEGACY_GROUPS = [
    ("river", "枕溪河街", "从渡口沿东岸逛到伞摊，过石桥去看染坊。",
     "RiverStreet 河街午后|ZhenxiDock 枕溪渡|TeaChoice 阿夏问座|TeaRain 靠河听雨|PaperUmbrella 陆伯的油纸伞|Dyer 接住布角|BlueCurtain 茶铺新帘|StoneCrossing 石桥望水|ZhenxiJournal 枕溪手记"),
    ("tale", "雨后旧渡", "这组照片会揭晓桥下的传说。想自己寻访，可以先跳到下一组。",
     "BambooStone 竹径石刻|MarketNight 两岸初灯|Guardian 停桨等候|RiverPhoto 旧渡留影|OldFerry 衔灯鲤|Boatman 老周认灯"),
    ("garden", "听荷屿", "从石阶走到听荷亭，过桥去看东岸的花。",
     "Arrival 初到听荷屿|Panorama 全岛|Dialogue 风铃的去处|Pines 松影|Bridge 过红桥|Lanterns 灯会|GardenV3 石阶远景|StartV2 旅人出发|Guide 栗子带路|Hanfu 青衣旅人"),
    ("life", "岛居日常", "喂鱼、种花、摸摸栗子，也可以只是看一场雪。",
     "Pet 摸摸栗子|Feed 一尾银鱼|Nuzzle 撒娇|Nap 小憩|Boating 泛舟|Bite 咬钩|Garden 药圃|Mature 花开|Courtyard 庭院|Lake 湖光|Rain 细雨|Mist 雾起|Snow 飘雪|Sunset 落日"),
    ("egret", "栖鹭洲", "过湖、寻音、复奏。白鹭飞过月洞门时，天光正好。",
     "Crossing 渡湖|Stern 船尾涟漪|ArrivalWest 登岸|EgretIsle 栖鹭洲|Cascade 碧潭|Spray 水雾|Listening 聆听|Melody 复奏|Leader 领飞|Wing 白羽|Sweep 掠过|Passing 过门|Flight 鹭归|Return 归鸟|Companion 白鹭同行"),
    ("camera", "摄影与遮挡", "原岛摄影机位、天气和亭檐渐淡测试。",
     "Still1 松亭|Still2 荷岸|Still3 红桥|Still4 旅人|Pond 浮光|Glow 晚照|Shower 阵雨|Dawn 清晨|Winter 冬日|PhotoControl 摄影存片|Steps 上阶|Threshold 亭前|Pavilion 亭中|Reverse 回望|Distant 远望|Overview 观景|Branches 枝头|Trunk 树下|Exit 出亭"),
]
NEW_GROUPS = [
    ("journey", "山海行旅", "沿山海图走向山林与海边，回到岛上陈列旅途的纪念。",
     "TravelMap 山海图|BambooWide 青竹坞|BambooNoon 竹林午后|MillRain 雨中水车|LostShrine 林间旧祠|FlowersWide 百花谷|GardenRain 雨润花田|StarsWide 星落湖|MeteorPool 星落湖夜色|FrostWide 云隐雪山|SnowPrints 雪地足迹|TempleWide 千灯古寺|BronzeBell 铜铃|SeaNight 南海群岛夜色|SeaWide 南海群岛|SeaShells 拾贝|FieldBook 山海手记|LeafAtHome 归岛陈列"),
    ("spirits", "山海灵兽", "这组照片会揭晓六处奇遇，可留待亲自寻访后再看。",
     "DeerMist 雾中见鹿|JadeDeer 青竹鹿|SpiritWings 花灵蝶|StarWhale 星尾鲸|SnowCat 雪羽狸|LanternCrane 引路鹤|TideKeeper 归潮龟"),
    ("neighbours", "街坊家书", "走进茶铺与染坊，听一段邻里近况。",
     "TeaRoom 茶铺小坐|IndigoRoom 染坊探访|Visiting 邻里探望|TownDiary 河街日记|MountainHerbs 山草包裹"),
    ("wardrobe", "旅人换装", "听荷、霜枫与月白三套衣装的实机近景。",
     "PortraitJade 听荷|PortraitMaple 霜枫|PortraitMoon 月白"),
    ("shore", "月下归亭", "循栗子的目光望向湖面，泛舟等待月亭。",
     "CatTracks 银色足迹|MoonPavilion 月下归亭"),
    ("fishing", "钓鱼图鉴", "溪流、星落湖与南海沙岸各有鱼群，鱼谱记录已经认识的鱼。",
     "StreamFishing 溪边垂钓|StarFishing 星落湖垂钓|TideFishing 南海沙岸垂钓|FishBook 鱼谱"),
    ("carry", "抱猫同行", "CarryCat 展示抱起栗子时的角色与猫咪姿态。", "CarryCat 抱起栗子"),
]
PENDING_SHOTS = {"MoonPavilion", "FishBook", "CarryCat"}
POLISH_GROUPS = [
    ("polish", "游览与岛居新貌", "操作帮助、随身行囊与持续主线指引，以及庭院和夜间浮灯。",
     "ControlsHelp 操作帮助|AdvancedHelp 环境与更多|ContextActions 此刻可做的事|Inventory 随身行囊|MainStoryGuide 主线指引|SeaArrivalAnimation 南海抵达|RefinedCourtyard 庭院修缮|FloatingLotusLights 湖上莲灯"),
    ("angling", "垂钓过程", "抛竿后观察水下鱼群，咬钩提竿，再交替收线与放松完成钓获。",
     "FishingCast 抛竿|UnderwaterFish 水下鱼群|FishingBite 咬钩|FishingEscape 脱钩游走|FishingStruggle 收线与放松|FishingLanding 钓获上岸"),
]
POLISH_SHOTS = {entry.split(" ", 1)[0] for _, _, _, raw in POLISH_GROUPS for entry in raw.split("|")}
UI_GROUPS = [
    ("jade", "交互与手记", "在角色身旁滚动选择动作，打开山海图查看各地线索。",
     "AtlasTabs 山海见闻|ActionScroll 动作翻页|UIPause 小憩"),
    ("archive", "重返庭园", "从标题页进入旅程，途中小憩时可保存和读取进度。",
     "ArchiveTitle 旅程起点|ArchivePause 途中小憩|ArchiveLoad 读取进度|ArchiveOverwrite 覆盖确认"),
]
UI_SHOTS = {entry.split(" ", 1)[0] for _, _, _, raw in UI_GROUPS for entry in raw.split("|")}
SCENE_GROUPS = [
    ("water", "荷塘与山泉", "看涟漪和水下的游鱼。星落湖两张照片相隔两秒。",
     "BlossomPond 百花谷荷塘|SnowSpring 雪山汤泉|TemplePond 古寺静池|StarShoal 星落湖游鱼|StarShoalLater 两秒后"),
    ("stalls", "枕溪新摊", "沿东岸北行，陆伯把三把油纸伞摆在檐前。", "UmbrellaStall 伞摊近景"),
]
SCENE_SHOTS = {entry.split(" ", 1)[0] for _, _, _, raw in SCENE_GROUPS for entry in raw.split("|")}
VERSIONS = {"33": "3.3", "34": "3.4", "35": "3.5", "36": "3.6"}


def image_size(path):
    with path.open("rb") as handle:
        header = handle.read(24)
    if len(header) != 24 or header[:8] != b"\x89PNG\r\n\x1a\n" or header[12:16] != b"IHDR":
        raise ValueError(f"Invalid PNG header: {path}")
    size = unpack(">II", header[16:24])
    if size != (1600, 900):
        raise ValueError(f"Expected 1600x900 screenshot, got {size}: {path}")


def build_gallery(project, version="34", folder=None):
    if version not in VERSIONS:
        raise ValueError(f"Unsupported gallery version: {version}")
    folder = (folder or project / f"PreviewV{version}").resolve()
    current = {path.stem: path for path in folder.glob("*.png")}
    shots, sources = {}, {}
    for earlier in VERSIONS:
        if int(earlier) >= int(version):
            break
        for path in (project / f"PreviewV{earlier}").glob("*.png"):
            shots[path.stem] = path
            sources[path.stem] = earlier
    shots.update(current)
    sources.update({name: version for name in current})
    if not shots:
        raise ValueError(f"No PNG screenshots found in {folder}")
    for path in shots.values():
        image_size(path)
    folder.mkdir(parents=True, exist_ok=True)

    def href(path):
        return quote(Path(os.path.relpath(path, folder)).as_posix(), safe="/.")

    def label(name):
        return f"V{VERSIONS[sources[name]]}" + (" 存档" if name not in current else "")

    def card(name, caption):
        if name not in shots:
            return (f'<div class="card pending"><span>{escape(caption)}</span>'
                    f'<small>待生成实机截图 · {escape(name)}.png</small></div>')
        link = escape(href(shots[name]), quote=True)
        return (f'<a class="card" href="{link}"><img loading="lazy" width="1600" height="900" '
                f'alt="{escape(caption, quote=True)}" src="{link}">'
                f'<span>{escape(caption)}</span><small>{label(name)}</small></a>')

    used, body, links = set(), [], []
    groups = (UI_GROUPS + SCENE_GROUPS if version == "36" else []) + (POLISH_GROUPS if version in ("35","36") else []) + (NEW_GROUPS if version != "33" else []) + LEGACY_GROUPS
    pending = (PENDING_SHOTS if version != "33" else set()) | (POLISH_SHOTS if version in ("35","36") else set())
    if version == "36":
        pending |= UI_SHOTS | SCENE_SHOTS
    section_count = 0
    for tag, title, note, raw in groups:
        entries = [entry.split(" ", 1) for entry in raw.split("|")]
        entries = [(name, caption) for name, caption in entries
                   if name in shots or name in pending]
        if not entries:
            continue
        section_count += 1
        links.append(f'<a href="#{tag}">{title}</a>')
        body.append(f'<section id="{tag}"><h2>{title}</h2><p>{note}</p><div class="grid">')
        for name, caption in entries:
            if name in used:
                raise ValueError(f"Screenshot assigned twice: {name}")
            used.add(name)
            body.append(card(name, caption))
        body.append("</div></section>")
    other = sorted(shots.keys() - used)
    if other:
        section_count += 1
        links.append('<a href="#other">其他实机截图</a>')
        body.append('<section id="other"><h2>其他实机截图</h2><div class="grid">')
        body.extend(card(name, name) for name in other)
        body.append("</div></section>")

    hero = next((name for name in ("FloatingLotusLights", "RefinedCourtyard", "MoonPavilion", "TravelMap", "BambooWide", "RiverStreet", "Arrival")
                 if name in current), next(iter(shots)))
    comparisons = {}
    if version == "36":
        hero = "TravelMap" if "TravelMap" in current else hero
        for name, title in (("TravelMap", "山海图"), ("ContextActions", "动作"), ("Dialogue", "交谈"),
                            ("Inventory", "行囊"), ("Arrival", "初到石阶"), ("PaperUmbrella", "伞摊"),
                            ("Dyer", "染坊"), ("StarsWide", "星落湖"), ("SnowPrints", "雪山"), ("BronzeBell", "古寺")):
            if name in current and (project / "PreviewV35" / f"{name}.png").is_file():
                comparisons[name] = ("35", title)
    if version == "35":
        for name, title in (("CarryCat", "抱栗子"), ("PortraitJade", "听荷"),
                            ("PortraitMaple", "霜枫"), ("PortraitMoon", "月白")):
            if name in current and (project / "PreviewV34" / f"{name}.png").is_file():
                comparisons[name] = ("34", title)
    for name, title in (("Still4", "旅人近景"), ("Arrival", "初到石阶")):
        if version != "36" and name in shots and (project / "PreviewV31" / f"{name}.png").is_file():
            comparisons[name] = ("31", title)
    compare = compare_script = ""
    if comparisons:
        pairs = {name: [href(project / f"PreviewV{old}" / f"{name}.png"), href(shots[name])]
                 for name, (old, _) in comparisons.items()}
        labels = {name: [f"V{old[0]}.{old[1]}", label(name)] for name, (old, _) in comparisons.items()}
        selected = next(iter(comparisons))
        buttons = "".join(f'<button data-shot="{name}" aria-pressed="{str(name == selected).lower()}">'
                          f'{title}</button>' for name, (_, title) in comparisons.items())
        compare = (f'<section id="duo"><div class="row"><h2>同机位对照</h2>{buttons}</div>'
                   '<p>选择画面，向左拖动滑块看新版，向右查看旧版。</p>'
                   f'<div class="compare"><img id="base" src="{escape(pairs[selected][0])}" alt="{labels[selected][0]}">'
                   f'<img id="next" class="new" src="{escape(pairs[selected][1])}" alt="{label(selected)}">'
                   f'<div class="trim"></div><b id="old-label" class="left">{labels[selected][0]}</b><b id="new-label" class="right">{label(selected)}</b></div>'
                   '<input id="split" type="range" min="0" max="100" value="50" aria-label="对照分界"></section>')
        compare_script = """<script>
const pairs=__PAIRS__,labels=__LABELS__,box=document.querySelector('.compare');
document.querySelector('#split').oninput=event=>box.style.setProperty('--cut',event.target.value+'%');
for(const button of document.querySelectorAll('[data-shot]'))button.onclick=()=>{
  for(const item of document.querySelectorAll('[data-shot]'))item.setAttribute('aria-pressed',String(item===button));
  const shot=button.dataset.shot;
  document.querySelector('#base').src=pairs[shot][0];
  document.querySelector('#next').src=pairs[shot][1];
  document.querySelector('#base').alt=document.querySelector('#old-label').textContent=labels[shot][0];
  document.querySelector('#next').alt=document.querySelector('#new-label').textContent=labels[shot][1];
};
</script>""".replace("__PAIRS__", json.dumps(pairs)).replace("__LABELS__", json.dumps(labels))
        links.insert(0, '<a href="#duo">同机位对照</a>')
    font = project / "Content/Fonts/LXGWWenKai-Regular.ttf"
    font_css = f'@font-face{{font-family:wenkai;src:url("{href(font)}")}}' if font.is_file() else ""
    counts = [f"{sum(source == source_version for source in sources.values())} 张 V{display}"
              + (" 截图" if source_version == version else " 存档")
              for source_version, display in reversed(tuple(VERSIONS.items()))
              if source_version == version or source_version in sources.values()]
    note = "本页收录 " + "、".join(counts) + "。" + ("存档截图保留来源标签。" if any(source != version for source in sources.values()) else "")
    page = """<!doctype html>
<html lang="zh-CN"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>听荷屿 · __VERSION__ 实机影集</title><style>
__FONT__
*{box-sizing:border-box}body{margin:0;color:#203e3a;background:#f7f4ea;font:18px/1.6 wenkai,serif}
main,nav{width:min(92%,1340px);margin:auto}header{padding:32px 0 20px;display:flex;flex-wrap:wrap;align-items:baseline;justify-content:space-between}
h1,h2,p{margin:0;font-weight:400}h1{font-size:clamp(34px,5vw,64px);letter-spacing:.11em}h2{font-size:32px;letter-spacing:.12em}
p,small{color:#546860}small{font:14px system-ui;letter-spacing:.04em}a{color:inherit;text-decoration:none}a:hover,a:focus-visible{color:#a74525}
nav{display:flex;gap:8px 24px;flex-wrap:wrap;padding:12px 0;border-block:1px solid #bec8b8}
section{margin:42px 0;scroll-margin:14px}.grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:24px 18px;margin-top:18px}
.card span,.card small{display:block;padding-top:6px}.card span:after{content:'↗';float:right;color:#8a6241}
img{display:block;width:100%;height:auto;border-radius:3px}.pending{padding:28px 20px;border:1px dashed #aab4a4;min-height:130px}.pending span:after{content:''}
.hero{display:block;margin-bottom:20px}.intro{margin:16px 0 24px}.compare{position:relative;margin-top:15px;--cut:50%}
.new,.trim{position:absolute;inset:0}.new{clip-path:inset(0 0 0 var(--cut))}.trim{border-left:2px solid white;left:var(--cut);pointer-events:none}
.compare b{position:absolute;top:4%;background:#0d2a2ee0;color:white;padding:3px 13px;font-weight:400}.left{left:3%}.right{right:3%}
input{width:100%;accent-color:#a74525;cursor:ew-resize;display:block;margin:12px 0}button{font:inherit;padding:2px 14px;background:transparent;border:1px solid #9ca99f;color:inherit;border-radius:3px;cursor:pointer}
button[aria-pressed=true]{color:white;background:#244b45}.row{display:flex;gap:8px;align-items:center;flex-wrap:wrap}.row h2{margin-right:auto}footer{padding:18px 0 44px;border-top:1px solid #bec8b8}
@media(max-width:820px){.grid{grid-template-columns:repeat(2,minmax(0,1fr))}nav{gap:6px 16px}.row h2{width:100%}}@media(max-width:520px){.grid{grid-template-columns:1fr}.compare b{font-size:14px}body{font-size:16px}}
</style></head><body><main><header><h1>听荷屿 · 实机影集</h1><small>__VERSION__　/　UE 5.8　/　WIN64</small></header>
<p class="intro">__NOTE__</p><a class="hero" href="__HERO__"><img width="1600" height="900" src="__HERO__" alt="听荷屿实机画面"></a></main>
<nav>__LINKS__</nav><main>__COMPARE____BODY__<footer><a href="#">回到页首 ↑</a>　·　<a href="__README__">玩法说明</a>　·　<a href="__PLAN__">开发计划</a></footer></main>__SCRIPT__</body></html>"""
    values = {"__VERSION__": f"V{VERSIONS[version]}", "__FONT__": font_css, "__NOTE__": note,
              "__HERO__": escape(href(shots[hero]), quote=True), "__LINKS__": "".join(links),
              "__COMPARE__": compare, "__BODY__": "\n".join(body), "__README__": href(project / "README.md"),
              "__PLAN__": href(project / "PLAN.md"), "__SCRIPT__": compare_script}
    for key, value in values.items():
        page = page.replace(key, value)
    (folder / "index.html").write_text(page, encoding="utf-8")
    print(f"Built {len(shots)} images in {section_count} sections at {folder / 'index.html'}")
    return folder / "index.html"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--version", choices=tuple(VERSIONS), default="34")
    parser.add_argument("--folder", type=Path, help="Override the output screenshot directory")
    arguments = parser.parse_args()
    build_gallery(Path(__file__).resolve().parents[1], arguments.version, arguments.folder)
