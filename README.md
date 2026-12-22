# Amazingly Fitting

Pebble watchface modelled on the default Amazfit Bip face: big LECO digits
(hours over minutes) with two configurable icon widgets underneath.

- Widgets: heart rate, steps, distance, active kcal, sleep, battery, phone
  connection, date, weather (Open-Meteo, no API key)
- Light/dark theme, icon accent color, optional step-goal bar/ring
- Timeline Quick View: the time re-centers above one widget of your choice
  (date by default)

Platforms: basalt, chalk, diorite, emery, flint, gabbro.

## Develop

```sh
pebble build
pebble install --emulator emery --vnc          # --vnc = headless, no window
pebble screenshot --emulator emery --vnc --no-open shot.png
pebble emu-set-timeline-quick-view --emulator emery --vnc on
pebble emu-app-config --emulator emery --vnc   # Clay settings page
```

Watch code is `src/c/main.c`; settings page is `src/pkjs/config.js`;
weather fetch is `src/pkjs/index.js`.

## License

MIT, see [LICENSE](LICENSE).
