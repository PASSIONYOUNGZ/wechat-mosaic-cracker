# 微信马赛克破解 Skill

**简体中文** · [English](README.en.md)

用**微信内置图片编辑器的方块马赛克**给聊天截图打码后，部分文字仍然有可能被识别。这个 Codex Skill 会根据色块的明暗分布，推测微信气泡里的中文、标点和数字。

## 实际演示

| 打码截图 | 未打码原图 |
| :---: | :---: |
| [![微信消息打码后](assets/demo.jpg)](assets/demo.jpg) | [![同一段微信对话的原图](assets/demo-original.jpg)](assets/demo-original.jpg) |

**只看打码图时的推测**

> 无敌了随便识别，我乱打几个字试试
>
> v 我 50

两条推测都与原图一致。

## 一句话安装

在 **Apple Silicon Mac** 上，先准备好 Codex、Xcode 命令行工具和 Homebrew（`/opt/homebrew`）。把下面这句话发给 Codex 即可。

```text
请把 https://github.com/PASSIONYOUNGZ/wechat-mosaic-cracker 安装到我的 Codex 技能目录，并在项目里运行 ./scripts/setup 完成依赖安装和自检。
```

安装脚本会用 Homebrew 补齐缺失的依赖，下载并校验小米 MiSans 字体分片，然后编译本地工具，用上面的示例检查网格检测和候选文字匹配。

<details>
<summary>也可以在终端执行这一行</summary>

```zsh
d="${CODEX_HOME:-$HOME/.codex}/skills/wechat-mosaic-cracker" && git clone https://github.com/PASSIONYOUNGZ/wechat-mosaic-cracker.git "$d" && "$d/scripts/setup"
```

如果已经克隆了仓库，进入项目目录运行 `./scripts/setup` 即可。

</details>

自检通过后，重新打开 Codex，附上打码截图，尽量保留原始分辨率。试试下面这句话。

```text
$wechat-mosaic-cracker 帮我看看两个气泡里可能写了什么，没把握的字请标出来。
```

## 为什么打了马赛克还能识别？

看上面的绿色气泡。一个方块的取色点落在黑色笔画上，整块就会偏深。落在绿色背景上，整块就会偏浅。单独看一块很难认出字，但把深浅方块连起来看，仍能推断笔画可能经过哪些位置。

用原图复核时，我们测得两个气泡的方块都是 **16 × 16 像素**。对比第一行的 126 个方块后发现，用原图每块左上角的像素预测方块亮度，整体误差最小。这是这组截图的实测结果，其他截图要重新测量。

只有打码图时，Skill 分三步推测文字。

1. **找网格。** 测量每个气泡的方块大小和起点，检查方块的亮度更像取自一个点，还是整块的平均值。
2. **试字体。** 如果同图还有清晰正文，就用它估计字体、字号和字距，再把候选文字按相同位置排出来，模拟打码效果。
3. **核对整句。** 逐块比较模拟结果和截图的明暗，再结合换行、标点和上下文筛选。多个字都能匹配时，列出备选或用 `□` 标明。

**识别有边界。** 纯色涂抹不会留下原来的笔画信息。缩放、反复压缩或方块过大也会减少线索。即使所有色块都对得上，也可能有多种读法。请勿把推测当作聊天凭证。

本地匹配脚本不上传图片。请只分析自己或获准使用的截图。除了 MiSans，还可以使用 Mac 自带的苹方，或自行添加华为 HarmonyOS Sans、OPPO Sans 和 vivo Sans。详见[字体和命令行指南](references/guide.zh-CN.md)。

本项目与微信及腾讯无隶属关系。
