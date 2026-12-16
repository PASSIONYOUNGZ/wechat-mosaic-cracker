# WeChat Mosaic Cracker

[简体中文](README.md) · **English**

Some Chinese messages remain readable after you use **the square mosaic tool in WeChat’s built-in image editor**. This Codex skill uses the pattern of light and dark blocks to suggest Chinese characters, punctuation and digits in chat bubbles.

## Example

**GPT-6.3 Astra** produced the readings below using this skill. Results may vary by model and screenshot.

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

On **Windows, macOS or Linux**, send this to Codex or another assistant that can install local skills and run commands.

```text
Install https://github.com/PASSIONYOUNGZ/wechat-mosaic-cracker and run its self-checks.
```

Screenshots can come from Android or iPhone. After installation, reopen your assistant and attach the pixelated screenshot at its original resolution. Try this prompt.

```text
Use wechat-mosaic-cracker to suggest a reading for each bubble and mark uncertain characters.
```

<details>
<summary>Setup instructions and requirements</summary>

Place the repository in the assistant’s skills directory as `wechat-mosaic-cracker`. Codex uses the `skills` directory under `CODEX_HOME`, normally `~/.codex/skills`. Check for local changes before updating an existing installation.

From the repository root, run `python scripts/portable.py setup` with Python 3.10 or later. Use `python3` or `py -3` as appropriate. The script uses venv and pip to install dependencies in an isolated environment, downloads and verifies MiSans, then tests grid detection and candidate matching on the example. Initial setup requires network access and compatible binary wheels. Python 3.12 is recommended.

The portable version detects regular square grids, ranks characters and checks whole messages. Apple Silicon Mac users with the native toolchain can also run `./scripts/setup` for automatic font ranking and block averaging. See the [operator guide](references/guide.en.md).

</details>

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
