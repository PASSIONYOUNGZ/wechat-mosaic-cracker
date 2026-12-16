# WeChat Mosaic Cracker

[简体中文](README.md) · **English**

How much of a WeChat message survives pixelation? This Codex skill compares mosaic blocks with rendered characters and uses context to suggest possible readings of Chinese messages.

## Example

| Pixelated screenshot | Original screenshot |
| :---: | :---: |
| [![Two pixelated WeChat messages](assets/demo.jpg)](assets/demo.jpg) | [![The same two messages without pixelation](assets/demo-original.jpg)](assets/demo-original.jpg) |

**Prediction from the pixelated screenshot alone**

> 无敌了随便识别，我乱打几个字试试
>
> v 我 50

Roughly, “Wow, it can read anything. Let me type something random to test it.” The second message could mean “Send me 50 on WeChat.”

Both predictions matched the original. In the second message, both `30` and `50` fit the pixelated image. The original confirms `50`.

## Install

This version runs on **Apple Silicon Macs** with Codex, Xcode Command Line Tools and Homebrew under `/opt/homebrew`.

```zsh
brew install pkgconf freetype fontconfig
git clone https://github.com/PASSIONYOUNGZ/wechat-mosaic-cracker.git \
  "${CODEX_HOME:-$HOME/.codex}/skills/wechat-mosaic-cracker"
```

Reopen Codex, attach the original screenshot and try this prompt.

```text
$wechat-mosaic-cracker Suggest a reading for each bubble and mark uncertain characters.
```

## Fonts and limitations

Start with PingFang on macOS. You can also add Xiaomi MiSans, Huawei HarmonyOS Sans, OPPO Sans and vivo Sans. Font files are distributed separately. See the [font and command-line guide](references/guide.en.md).

The local matching scripts do not upload images. Only analyze screenshots you own or have permission to use. Opaque fills remove character detail. Compression, resizing and the pixelation method can all affect the result. Never rely on an estimate as evidence of a conversation.

This project is independent of WeChat and Tencent.
