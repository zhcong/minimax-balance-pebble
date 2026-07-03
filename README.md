# MiniMax Balance
install: [jump to peeble store](https://apps.repebble.com/minimax-balance_d905c29fb79d436f803a64df)  
A Pebble watch app that displays MiniMax Code Plan usage balance.

<table><tr><td><img src="screenshot.png" width="144"></td><td><img src="screenshot1.png" width="144"></td></tr></table>

## Features

- 5h limit usage percentage with progress bar
- Weekly limit usage percentage with progress bar
- 5h window reset countdown
- Press SELECT to refresh manually
- Settings page: API Key, Region (China/Overseas), Theme

## Settings

Open app settings in the Pebble mobile app:

| Option | Description |
|--------|-------------|
| Subscription Key | Your MiniMax Subscription Key |
| Region | China (minimaxi.com) / Overseas (minimax.io) |
| Theme | A - Classic Red / D - Dark + Accent |

## Build & Install

```sh
pebble build
pebble install --phone <ip>
```

## Project Layout

```
src/c/test.c         C layer - UI and interaction
src/pkjs/index.js    JS layer - network and config
resources/icon.png   App icon
package.json         Project metadata
```
