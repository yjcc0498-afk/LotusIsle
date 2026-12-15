# 听荷屿 · 山海拾遗 | Lotus Isle

带着小猫栗子，从湖心的石阶出发。沿河街去茶铺听雨，帮街坊捎一包山草，或等到晴夜，去星落湖看星尾鲸浮出水面。

![听荷屿的松亭、莲池和通往小岛的红桥](Docs/Screenshots/v36-Overview.jpg)

**V3.6 · Windows x64 · Unreal Engine 5.8 · C++ · 单人探索**

[玩法与存档](Docs/Play.md) · [编译与打包](Docs/Development.md) · [工程索引与版本记录](PLAN.md#工程索引) · [庭园素材](Art/README.md) · [角色制作](Tools/People34/REVIEW.md)

## 开始游玩

在仓库的 **Releases** 中查找 `LotusIsle-v3.6-Win64.zip`。如果尚未发布附件，可以按下方说明从源码运行。GitHub 的 **Code → Download ZIP** 提供开发工程。

完整解压游戏包，打开 `LotusIsle` 文件夹，双击 `LotusIsle.exe`。请保留旁边的 `Engine` 和 `LotusIsle` 两个文件夹。游玩无需安装 UE。若提示缺少运行库，运行包内的 `Engine\Extras\Redist\en-us\vc_redist.x64.exe`。

用 **WASD** 行走，按 **E** 和街坊交谈或打开动作菜单，按 **F** 跟着金色路径走。**V** 展开山海图，**P** 拍照，**Esc** 打开存档和退出菜单。

## 沿途风物

九处山水由渡口和山路相连。可以顺着线索寻找六处灵兽，也可以留下来钓鱼、照料药圃、修缮庭院。主线没有时间限制。

| 在听荷屿抱起栗子 | 枕溪镇的河街 |
| --- | --- |
| ![青衫旅人抱起栗子](Docs/Screenshots/v36-CarryCat.jpg) | ![沿河的商铺和石桥](Docs/Screenshots/v36-RiverStreet.jpg) |
| **云隐雪山的汤泉** | **星落湖的晴夜** |
| ![雪地里的竹筒和温泉](Docs/Screenshots/v36-SnowSpring.jpg) | ![星尾鲸从水面跃起](Docs/Screenshots/v36-StarWhale.jpg) |

## 从源码运行

在 Windows 上安装 UE 5.8、支持该版本的 Visual Studio C++ 游戏开发工具和 Windows SDK。项目已包含导入好的资源，首次编译无需安装 Blender 或重新下载素材。

在工程根目录打开 PowerShell，按实际安装位置设置 `UE_HOME`。

```powershell
$env:UE_HOME = 'D:\Epic Games\UE_5.8'
.\Tools\build.cmd
```

编译成功后，用 UE 5.8 打开 [LotusIsle.uproject](LotusIsle.uproject)，点击 **Play**。初始地图 `Entry` 为空，游戏运行时会生成场景。构建 Windows 发行版请参阅[开发与验证](Docs/Development.md)。

## 资源与许可

[庭园素材清单](Art/Sources/manifest.json)列出了来自 Poly Haven 的 CC0 资源。霞鹜文楷字体随附 [SIL Open Font License](Content/Fonts/OFL.txt)。这些许可仅适用于相应的素材和字体。
