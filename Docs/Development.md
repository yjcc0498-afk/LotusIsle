# 开发与验证

UE 5.8 打开 LotusIsle.uproject，点击 Play。Entry 编辑地图为空，场景与交互在运行时构造。默认引擎目录为 `D:\Epic Games\UE_5.8`，可通过 UE_HOME 指向同版安装。

| 工具 | 用途 |
|---|---|
| `Tools/build.cmd` | 关闭编辑器后编译 |
| `Tools/verify_editor.ps1 -Version 36` | 串行执行编辑器十三组回归 |
| `Tools/journey.cmd Pose` | 单独运行抱猫与姿态回归，也支持 Trail、Loop、Portrait、LifeStory、Shore |
| `Tools/package.cmd 36` | 构建 Win64 Shipping 至 ReleaseV36/Windows，显式传版本号 |
| `Tools/verify_release.ps1 -Version 36` | 运行发行版十三组回归，收集 PreviewV36 截图与结果 |
| `Tools/verify_launcher.ps1 -Version 36` | 通过根启动器运行离屏姿态检查，核对新旧玩家存档和运行库安装包 |
| `python Tools/paint_ui.py` | 使用 Pillow 与 NumPy 生成 Content/Jade 的青绿描金底图和图标 |
| `python Tools/preview_index.py --version 36` | 重建 V3.6 离线实机影集 |
| `python Tools/share.py --version 36` | 生成 V3.6 分享 ZIP，校验 CRC 并写出 SHA-256 |
| `python -m unittest discover -s Tools/tests -v` | 运行发布工具与主线指引的 Python 标准库回归 |
| `Tools/people_studio.py` | 人物离线对照与 FBX 骨骼、权重校验，说明见 Tools/People34/REVIEW.md |

人物由 `Tools/hanfu.py` 程序化生成，使用 22 根骨骼驱动三套旅人衣装和六位居民。眼睑、发束、交领、衣摆和袖口使用曲面与沿曲线生成的饰边。UE 通过 `Tools/rig.cmd` 导入模型并绑定布料、皮肤、头发、金属、皮革与眼睛六种材质。衣摆与飘带使用阻尼弹簧。近距离交谈采用双人镜头，跨区使用可跳过的 UE 实时镜头。可查看[人物对照与制作说明](../Tools/People34/REVIEW.md)。

## 重新导入美术资源

部分纹理保留了初次导入时的绝对路径。换电脑后如需重新导入，请在 UE 的资产导入设置中重新选择 [Art/Sources](../Art/Sources) 下的同名文件。普通编译和运行使用已导入的资产。可运行 `python Tools/verify_art.py` 核对素材清单。

## 本地输出与发布

- 在工程根目录执行上表命令。打包和验证时显式传入版本号 36，部分脚本保留了旧版默认值。主线测试需要 g++，Windows 脚本测试需要 PowerShell。
- 回归截图与报告写入 `PreviewV36/`。有旧截图时，影集会自动增加同机位对照。完整影集、编译缓存和存档留在本地。
- 在生成的 `ReleaseV36/Windows/` 目录核对游戏后，运行 `python Tools/share.py --version 36`。该脚本把[玩法说明](Play.md)和字体许可放入便携包。
- 在 GitHub Releases 附加 `ReleaseV36/LotusIsle-v3.6-Win64.zip` 及同名的 `.zip.sha256` 文件。更新发行包时应同时更新校验文件。自动生成的 Source code 压缩包仅含工程文件。
- 提交配置前检查 UE 编辑器是否重新写入了本机的 Android File Server 令牌。项目面向 Win64，仓库默认关闭该服务。

## 已知限制

本版本保持风格化造型。部分装饰物可穿过，近景可能有帽檐、衣袖与道具穿插。已抽看人物、钓鱼动作、水面与实时转场的实机截图，台阶贴地与手指接触尚未逐帧检查。禁音离屏测试未覆盖听感、长时间自由操作和不同硬件的体验。
