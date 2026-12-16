# 微信马赛克破解 Skill

**简体中文** · [English](README.en.md)

微信聊天截图打了马赛克，还能看出写了什么？这个 Codex Skill 会比较色块和字形，结合上下文推测被遮挡的中文消息。

## 实际演示

| 打码截图 | 未打码原图 |
| :---: | :---: |
| [![微信消息打码后](assets/demo.jpg)](assets/demo.jpg) | [![同一段微信对话的原图](assets/demo-original.jpg)](assets/demo-original.jpg) |

**只看打码图时的推测**

> 无敌了随便识别，我乱打几个字试试
>
> v 我 50

两条推测都与原图一致。第二条里，`30` 和 `50` 都能匹配打码图，原图确认是 `50`。

## 安装

当前版本适用于 **Apple Silicon Mac**，需要 Codex、Xcode 命令行工具和安装在 `/opt/homebrew` 的 Homebrew。

```zsh
brew install pkgconf freetype fontconfig
git clone https://github.com/PASSIONYOUNGZ/wechat-mosaic-cracker.git \
  "${CODEX_HOME:-$HOME/.codex}/skills/wechat-mosaic-cracker"
```

重新打开 Codex，附上原始截图，输入下面这句话。

```text
$wechat-mosaic-cracker 帮我看看两个气泡里可能写了什么，没把握的字请标出来。
```

## 字体与使用范围

可直接使用 Mac 上的苹方，也可以补充小米 MiSans、华为 HarmonyOS Sans、OPPO Sans 和 vivo Sans。字体文件需要单独获取。[字体导入和命令行用法](references/guide.zh-CN.md)

本地匹配脚本不上传图片。只分析自己或获准使用的截图。纯色覆盖无法提供原字形，压缩、缩放和不同打码方式也会影响判断。请勿把推测当作聊天凭证。

本项目与微信及腾讯无隶属关系。
