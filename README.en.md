# WeChat Mosaic Cracker

[简体中文](README.md) · **English**

Some Chinese messages remain readable after you use **the square mosaic tool in WeChat’s built-in image editor**. This Codex skill uses the pattern of light and dark blocks to suggest Chinese characters, punctuation and digits in chat bubbles.

## Example

| Pixelated screenshot | Original screenshot |
| :---: | :---: |
| [![Two pixelated WeChat messages](assets/demo.jpg)](assets/demo.jpg) | [![The same two messages without pixelation](assets/demo-original.jpg)](assets/demo-original.jpg) |

**Prediction from the pixelated screenshot alone**

> 无敌了随便识别，我乱打几个字试试
>
> v 我 50

Roughly, “Wow, it can read anything. Let me type something random to test it.” The second message could mean “Send me 50 on WeChat.”

Both predictions matched the original.

## Install with one prompt

On an **Apple Silicon Mac** with Codex, Xcode Command Line Tools and Homebrew (`/opt/homebrew`), send this sentence to Codex.

```text
Install https://github.com/PASSIONYOUNGZ/wechat-mosaic-cracker in my Codex skills directory and run ./scripts/setup from the repository to install dependencies and run the self-checks.
```

The script uses Homebrew to install missing dependencies, downloads and verifies Xiaomi MiSans font files, then builds the local matcher and checks grid detection and candidate matching against the example above.

<details>
<summary>Or run one line in Terminal</summary>

```zsh
d="${CODEX_HOME:-$HOME/.codex}/skills/wechat-mosaic-cracker" && git clone https://github.com/PASSIONYOUNGZ/wechat-mosaic-cracker.git "$d" && "$d/scripts/setup"
```

If you already cloned the repository, run `./scripts/setup` from its root.

</details>

Once the checks pass, reopen Codex and attach the pixelated screenshot at its original resolution if possible. Try this prompt.

```text
$wechat-mosaic-cracker Suggest a reading for each bubble and mark uncertain characters.
```

## Why can pixelated text still be read?

Look at the green bubbles above. When the sampled pixel falls on a black stroke, the entire block looks dark. When it falls on the green background, the block looks light. Together, the blocks give clues about where the strokes ran.

Both bubbles in this example have **16 × 16 pixel blocks**. We compared 126 blocks in the first line with the original screenshot. Sampling the top-left pixel of each block gave the smallest overall brightness error. Other screenshots may use a different grid or sampling method.

With only a pixelated screenshot, the skill works in three steps.

1. **Find the grid.** Measure the block size and origin in each bubble. Test whether a single pixel or the average brightness of a block better explains the pattern.
2. **Match the font.** Use any clear message text in the same screenshot to estimate the font, size and spacing. Render candidate text in the same position and simulate pixelation.
3. **Check the whole message.** Compare the simulated and observed blocks, then check line breaks, punctuation and context. List plausible alternatives or mark uncertain characters with `□`.

**Limits.** A solid fill removes the underlying stroke information. Resizing, repeated compression and large blocks can also leave too few clues. Different texts can produce identical patterns. Never rely on an estimate as evidence of a conversation.

The local matching scripts do not upload images. Only analyze screenshots you own or have permission to use. In addition to MiSans, you can use PingFang on macOS or add Huawei HarmonyOS Sans, OPPO Sans and vivo Sans. See the [font and command-line guide](references/guide.en.md).

This project is independent of WeChat and Tencent.
