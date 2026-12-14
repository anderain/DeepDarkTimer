# DeepDarkTimer

<p align="center">
  <img src="tools/website/app/assets/images/hero-image.webp" alt="DeepDarkTimer running on an M5Stack PaperS3" width="240">
</p>

DeepDarkTimer is an e-ink darkroom timer for the **M5Stack PaperS3** (ESP32-S3, 960 × 540 e-ink display).

- Project Website: [deepdarktimer.siberian.moe](https://deepdarktimer.siberian.moe/)
- Get firmware: [Release](https://github.com/anderain/DeepDarkTimer/releases) | [M5Burner](https://burner.m5stack.com/EQ67Y6)

## Usage

### Add a recipe

From the Launcher, tap **Add recipe**. Give the film and developer a name, then set the five step times: Develop, Stop, Fix, Wash Aid, and Wash. Save the recipe to the SD card.

### Countdown timer

Tap **Start** next to a recipe to open the timer screen. Use **Start / Pause / Resume** to control the countdown, **Next** to move to the next step, and **Reset** to begin again. The progress bar and remaining time follow the selected recipe. When the timer is idle, paused, or done, **Back** returns to the Launcher.

### Import and export recipes

Use the DeepDarkTimer recipe editor website to create up to 20 recipes in bulk. Export them as `dev.ddb`, then copy the file to the root of the PaperS3 SD card. The website can also import an existing `dev.ddb` so you can edit it. Everything runs in your browser; no data is uploaded. The editor source lives in `tools/website`.

### Settings

Open **Settings** from the Launcher to toggle the developing-tank animation, the shake and reminder sounds, and the end-of-step sound. The language can be switched between English and Chinese from the Launcher. Settings are saved to the SD card when the device is powered off.

## License

MIT — see [LICENSE](LICENSE).
