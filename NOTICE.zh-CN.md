# 源码致谢与版权说明

**[English](NOTICE) | [ไทย](NOTICE.th.md) | 简体中文**

## 源码来源

本工作版本继续基于以下地址发布的 SA-MP Mobile 源码开发：

https://github.com/siwode1/samp-mobile/

修改或重新发布代码时，请保留这项来源声明，并明确标记后来所做的修改。不要把本工作版本中新增的内容说成是上游作者编写的。

项目更早的历史还注明了对 Alyn SA-MP Mobile 的致谢：

https://github.com/Fiki-io/Alyn-Samp-Mobile

原有源文件中的版权头和作者声明继续保留。Alyn 的致谢属于项目历史的一部分，不会取代上面 siwode1/samp-mobile 的来源说明。

## 项目许可证

仓库中的项目主体源码标记为 **GNU General Public License version 3.0（GPL-3.0）**。完整许可证文本见 [LICENSE](LICENSE)。

第三方库有各自的许可证和版权声明。组件清单及仓库中提供的许可证文本见 [THIRD_PARTY_NOTICES.md](third_party/licenses/THIRD_PARTY_NOTICES.md)。

修改源码时，请勿删除原有版权头或第三方组件的许可证声明。

## 仓库不包含游戏专有资源

本源码仓库不提供 Rockstar Games 的专有文件。用户必须从自己有权使用的游戏副本中，在本机准备以下文件：

- GTA: San Andreas Android v2.10 原生库，例如 libGTASA.so 和 libImmEmulatorJ.so。
- GTA:SA APK Assets 和游戏数据，包括相关 OBB 文件。
- 本地构建所需的其他专有游戏资源。

这些文件不属于项目源码，不得提交到仓库，也不得随项目源码重新分发。

项目已移除商业 UI 字体并改用开源字体。所用字体的许可证记录在 [THIRD_PARTY_NOTICES.md](third_party/licenses/THIRD_PARTY_NOTICES.md)。

## 第三方组件

项目使用或参考了 AndroidModLoader、MonetLoaderOSS、Dear ImGui、spdlog、RapidJSON、RakNet、Opus、OpenAL Soft、UnRAR、7-Zip 等组件。每个项目都有自己的许可证和署名要求，请分别遵守。完整清单和许可证文件位于 [third_party/licenses/](third_party/licenses/)。

BASS / BASS_SSL 按照 Un4seen Developments 提供的条款使用。上游允许非商业用途免费使用；商业分发需要另行取得 [Un4seen Developments](https://www.un4seen.com/) 的许可证。

UnRAR 有额外的使用条件。修改或重新分发该组件前，请阅读 [UnRAR-License.txt](third_party/licenses/UnRAR-License.txt)。

## 免责声明

本项目与 Rockstar Games、Take-Two Interactive 或 SA-MP 官方团队没有隶属、赞助或授权关系。

GTA: San Andreas、游戏数据、商标及专有文件均归各自权利人所有。请勿公开分发游戏二进制文件、Assets、OBB，或包含这些内容的安装包。
