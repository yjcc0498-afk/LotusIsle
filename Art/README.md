# 听荷屿 V3 · 庭园素材库

## 文件与来源

GardenStudio.blend 中按行摆放了 22 个可复用物体，FBX 在 Library。library.json 中的尺寸单位为米。松与花树各拆成树干和树冠，复用时把同一树种的两部分放到同一个原点，一起旋转和缩放。树干来自 Tools/garden_studio.py 的样条树干与分支，树冠由分层的叶簇构成。两个树冠材质读取 UV 的色差与叶梢权重。建议在 UE 里检查风与积雪效果，Blender 提供几何和基础颜色预览。

从 [Poly Haven](https://polyhaven.com/license) 选取的源资产采用 CC0。Sources/manifest.json 是下载地址、文件 MD5 与来源的对应表。原始文件保留在 Sources，处理后网格在 Library。下表只说明来源文件，不把整个游戏或自制资源标记为 CC0。

| 用途 | 资源 |
|---|---|
| 岸岩和坡石 | [Rock Moss Set 01](https://polyhaven.com/a/rock_moss_set_01) · [Rock Moss Set 02](https://polyhaven.com/a/rock_moss_set_02) |
| 林下植被 | [Fern 02](https://polyhaven.com/a/fern_02) · [Shrub 02](https://polyhaven.com/a/shrub_02) · [Grass Medium 01](https://polyhaven.com/a/grass_medium_01) · [Flower Heliophila](https://polyhaven.com/a/flower_heliophila) |
| 古树、石阶 | [Pine Bark](https://polyhaven.com/a/pine_bark) · [Mossy Rock](https://polyhaven.com/a/mossy_rock) |
| 木作、瓦片 | [Japanese Cedar Planks](https://polyhaven.com/a/japanese_cedar_planks) · [Grey Roof Tiles 02](https://polyhaven.com/a/grey_roof_tiles_02) |
| 地表和浅水 | [Stony Dirt Path](https://polyhaven.com/a/stony_dirt_path) · [Forest Ground 04](https://polyhaven.com/a/forest_ground_04) · [Clean Pebbles](https://polyhaven.com/a/clean_pebbles) |

## 制作流程

1. 现有资源可离线使用。python Tools/verify_art.py 核对源文件和 UE 导入清单。Tools/fetch_art.py 仅在需要重取原始素材时使用，依赖 requests。
2. 在 Blender 5.2 后台运行 Tools/garden_studio.py，处理扫描模型的坐标、枢轴、减面和单独导出，重建古松、花树并保存相对纹理路径。执行前另存手工修改。UV 保留原始映射，比例转换在 FBX 导出和导入时完成。
3. Tools/art.cmd 通过 UE Python 导入缺失的模型和纹理。已存在的模型如需更新，用编辑器的重新导入功能。Tools/pbr.cmd 重建材质并关联到模型，直接编辑材质之前请复制一份。
4. 颜色使用 sRGB，DX 法线使用 Normalmap，ARM 关闭 sRGB，红通道给 AO、绿通道给粗糙度。庭园建筑与草石属于非金属。地面混合林地和土路两套贴图。叶簇、角色、光源和水面各用适合自身的材质，不强制套用相同的贴图。引擎内共 43 张新增贴图和 15 个新增材质。
5. 双方向光、级联动态阴影、局部灯火、高度雾与随天候变化的材质共同控制画面。保持 DX11 / SM5。没有切换到 Lumen 或 Nanite。光照、色彩与镜头设定见 Life.cpp、Isle.cpp、Habitat.cpp。
6. 水面使用镜像相机采集的 HDR 颜色与逆透明度，按视口比例设置渲染目标，横向 1280 像素。静止时降低更新频率。捕捉排除水面自身、鱼、水底、雨雪及动态阴影等，降低额外开销。Tools/lake.hlsl 根据水深和视角混合背景、天空与多点采样的倒影，并使用船只航迹和入水时间控制涟漪。浅滩的透光和卵石光斑来自 Shallows.hlsl 和 Pebbles.hlsl。采用程序化波形，不提供流体物理模拟。
7. 微缩效果使用实景 3D 摄影机的视场、焦距感、感光面宽度、光圈及焦平面。拍摄时保留镜中水纹，渲染水面后再处理景深。截图直接由 UE 输出。
