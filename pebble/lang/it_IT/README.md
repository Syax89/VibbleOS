# Italian language pack

A separate, removable pack: the firmware itself stays in English, and anything
the catalog does not translate is shown in English.

`it_IT.po` starts from the community translation in
[pebbleos-translations](https://github.com/coredevices/pebbleos-translations)
(`it_IT/tintin.po` at `69509b7e8`, Apache-2.0). VibbleOS strings and wording
override it.

Build the pack:

```sh
tools/language_pack.py pebble/lang/it_IT/it_IT.po it_IT-VibbleOS.pbl
```

Install it by opening the `.pbl` file with the Pebble phone app, then pick the
language on the watch under Settings, Display, Language. Selecting English, or removing the pack,
undoes it.
