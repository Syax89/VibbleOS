# Italian language

On Time 2 (obelix), this catalog is built into the VibbleOS firmware: it is
listed as *Italiano* under *Settings > Display > Language* with no `.pbl` file
to load, and new texts arrive with each firmware update. Other boards have
only English built in; for Italian they use the removable pack.

`it_IT.po` starts from the community translation in
[pebbleos-translations](https://github.com/coredevices/pebbleos-translations)
(`it_IT/tintin.po` at `69509b7e8`, Apache-2.0). VibbleOS strings and wording
override it. Anything the catalog does not translate is shown in English.

The catalog declares the locale `it_CH`, not `it_IT`. The Pebble phone app
replaces an installed pack with the published one of the same locale when their
versions differ, which would drop the VibbleOS strings; no `it_CH` pack is
published. Watchfaces that look for exactly `it_IT` will not see it as Italian.

Build the pack (for 1.0.0 and other boards):

```sh
tools/language_pack.py pebble/lang/it_IT/it_IT.po it_IT-VibbleOS.pbl
```

Install it by opening the `.pbl` file with the Pebble phone app, then pick the
language on the watch under Settings, Display, Language. Selecting English, or
removing the pack, undoes it. On Time 2 an installed Italian pack is listed only
once and the built-in catalog takes precedence.
