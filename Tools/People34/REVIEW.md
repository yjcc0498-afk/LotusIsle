# 听荷屿人物与衣装

本轮保留九套资产的名称和 22 根骨骼。旅人穿「听荷」时戴斗笠，另有「霜枫」和「月白」两套换装。六位居民沿用游戏内的名字。

## UE 实机对照

[旅人与栗子](Review/CharacterInGame.png) 由 V3.4 与 V3.5 发行版的 PortraitMoon 和 CarryCat 截图同区域裁切拼成。上排可看颈部和交领，下排可看抱猫时的比例与双手位置。[近景交谈](../../Docs/Screenshots/v35-Dialogue.jpg) 采用游戏内的双人镜头。

## 离线预览

- [九套正面半身像](Review/AllCharacters.png) 标出游戏名和资产名。旅人、阿棠与紫苏的鬓发分束清晰，眼尾向外延伸。
- [面部与领口对照](Review/PortraitComparison.png) 以四分之三视角比较旅人、阿棠和陆伯。左列来自 20:25 导出后保存的 `crafted` 留图，右列由 21:02 的 `Hanfu.blend` 渲染。可见眼睑与脸颊弧度的变化，短内襟收进长外襟下方。
- [身形与衣摆](Review/FullBodyReview.png) 展示这三人的正面全身、斜侧全身和侧面半身。旅人的后发束从帽沿下方沿弧线垂落，静姿侧视下发梢与背篓提梁之间可见空隙。

**内襟遮挡复核**　另将 20:50 和 21:02 两次导出的同角度渲染逐一对照。九套正面图中，短内襟上端的衣身色缺口与长外襟内缘的小色斑均已消失。旅人、阿棠与陆伯的四分之三视图也能看到连续的衣襟和滚边。

当前预览使用 Blender Cycles 的独立布光和六种源材质。离线检查仅覆盖模型数据和静止外观，UE 内的材质表现、动画及随身物件遮挡需要单独复核。

## FBX 回读记录

2026-12-14 使用 Blender 5.2.2 LTS 逐个回读 21:01:51 至 21:02:02 导出的九套 FBX，全部通过。与 20:50 版相比，各套的顶点数、多边形数和面角数保持不变。[验证明细](Review/verified-source.json) 记录源文件、骨骼基准和每个 FBX 的 SHA-256，以及分材质面数、颜色摘要和骨骼参考位置。

| 角色或衣装 | 资产 | 顶点 | 多边形 | 带颜色的面角 |
|---|---|---:|---:|---:|
| 旅人 · 听荷 | Traveler34 | 56,420 | 52,745 | 214,596 |
| 阿棠 | Tang34 | 73,319 | 69,885 | 283,598 |
| 紫苏 | Zisu34 | 64,195 | 60,813 | 247,242 |
| 阿夏 | Xia34 | 58,621 | 55,473 | 225,490 |
| 阿砚 | Yan34 | 57,985 | 54,993 | 223,430 |
| 陆伯 | Lu34 | 53,223 | 50,465 | 205,014 |
| 老周 | Zhou34 | 54,153 | 51,265 | 208,214 |
| 旅人 · 霜枫 | Maple34 | 57,469 | 54,549 | 221,654 |
| 旅人 · 月白 | Moon34 | 60,379 | 57,163 | 232,262 |
| 合计 | 9 套 | 535,764 | 507,351 | 2,061,500 |

- **材质**　每套都按顺序使用 `Cloth35`、`Skin35`、`Hair35`、`Metal35`、`Leather35`、`Eyes35`。六个槽均有面使用。回读后每个面的材质索引与源网格一致。
- **颜色**　`Color` 存在于每个面角。同一顶点若被多个面共享，按面分别计数。面角对应的顶点序列和每个面角的 8 位 sRGB 颜色及 Alpha 与源网格一致。
- **骨骼**　源骨骼名称、父级与头尾坐标和 [骨骼基准](rig_reference.json) 一致。FBX 回读后检查名称、父级和骨骼头的世界坐标，最大位置误差约 0.0000248 厘米，允许误差小于 0.003 厘米。
- **几何与权重**　回读后顶点数与源网格一致。两端的顶点坐标和 `UVMap` 坐标都为有限值，每个顶点的权重和与 1 的差值小于 0.00001。

## 复现

在项目根目录使用 PowerShell，先回读磁盘上的 FBX。此命令只写验证报告，不重新导出模型。脚本断言失败时 Blender 返回非零退出码。

```powershell
$blender = 'E:\Blender Foundation\Blender 5.2\blender.exe'
& $blender --factory-startup --background --threads 2 --python-exit-code 1 --python Tools/people_studio.py -- --tag verified --verify-fbx --validate-only
if ($LASTEXITCODE -ne 0) { throw 'FBX 验证失败' }
```

接着用四线程分两批渲染 21 张 350 × 410 的图，再用系统 Python 和 Pillow 拼图。本轮使用 Pillow 12.2.0 和 Windows 微软雅黑字体。对照图左列依赖 `Tools/PeopleReview` 中旅人、阿棠和陆伯的 `crafted-*-quarter.png`。

```powershell
$renderOut = "$env:TEMP\LotusIsleReview35-2102"
$common = @('--factory-startup','--background','--threads','4','--python-exit-code','1',
            '--python','Tools/people_studio.py','--','--output',$renderOut,
            '--tag','current','--resolution-percentage','50','--samples','24')
& $blender @common --views front
if ($LASTEXITCODE -ne 0) { throw '正面渲染失败' }
& $blender @common --views quarter side full full-quarter --characters Traveler34 Tang34 Lu34
if ($LASTEXITCODE -ne 0) { throw '多视角渲染失败' }
python Tools/People34/Review/sheets.py $renderOut
```
