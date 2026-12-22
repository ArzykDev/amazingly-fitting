# Amazingly Fitting

[![Build](https://github.com/ArzykDev/amazingly-fitting/actions/workflows/pebble.yml/badge.svg)](https://github.com/ArzykDev/amazingly-fitting/actions/workflows/pebble.yml)

Pebble watchface modelled on the default Amazfit Bip face: big LECO digits
(hours over minutes) with two configurable icon widgets underneath.

- Widgets: heart rate, steps, distance, active kcal, sleep, battery, phone
  connection, date, weather, and any of the five complications picked in the
  Pebble app (phone battery, next event, readings from other plugins)
- Light/dark theme, icon accent color, optional step-goal bar/ring
- Timeline Quick View: the time re-centers above one widget of your choice
  (date by default)

Platforms: basalt, chalk, diorite, emery, flint, gabbro.

Weather and complications come from plugins and need Pebble mobile app 2.0.0
or later. The rest works without a phone.

![emery](store/screenshots/emery_1.png) ![gabbro](store/screenshots/gabbro_1.png) ![basalt](store/screenshots/basalt_1.png)

## Develop

Needs SDK 4.44 or later.

```sh
node test.js                                   # phone-side logic, no watch needed
pebble build
pebble install --emulator emery --vnc          # --vnc = headless, no window
pebble screenshot --emulator emery --vnc --no-open shot.png
pebble emu-set-timeline-quick-view --emulator emery --vnc on
pebble emu-app-config --emulator emery --vnc   # Clay settings page
```

Watch code is `src/c/main.c`; settings page is `src/pkjs/config.js`;
plugin readings are handled in `src/pkjs/index.js`.

## Releases

GitHub Actions tests and builds every push and pull request. To release, bump
`version` in `package.json`, commit it, and push a matching tag:

```sh
git tag v1.2.3
git push origin v1.2.3
```

The tagged build attaches the `.pbw` to a
[GitHub Release](https://github.com/ArzykDev/amazingly-fitting/releases).
Upload that file to the Pebble appstore with `pebble publish --pbw <file>`.

## License

MIT, see [LICENSE](LICENSE).
