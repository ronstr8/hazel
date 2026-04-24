# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

Hazel is a C-based e-commerce CGI application (version 5.0.1). It builds two CGI binaries — `hazel.cgi` (the customer-facing storefront) and `ham.cgi` (the Hazel Administration Module) — deployed to a web server's CGI directory. The build system is GNU Autotools (autoconf/automake/libtool).

## Build commands

### First-time bootstrap (regenerate configure scripts)

```bash
./bootstrap.sh
```

This runs `autoupdate`, `aclocal`, `autoconf`, `autoheader`, and `automake --add-missing --copy` in both the root and `plugins/` directories. Run it when `configure.ac` or `Makefile.am` changes, or after `make distclean`.

### Standard build

```bash
./configure && make
```

On Mac OS X, plugins require:
```bash
./configure --disable-plugins && make
```

On Mac, the crypto library name differs — if you see `-lcrypt` linker errors, change `LD_CRYPT = -lcrypt` to `LD_CRYPT = -lcrypto` in `Makefile`.

### Useful make targets

```bash
make clean       # clean build artifacts
make distclean   # full clean including configure state (needed before re-bootstrapping)
make strip       # strip debug symbols from *.cgi binaries
```

### Re-bootstrapping after toolchain errors

If you get `./libtool: line 642: X--tag=CC: command not found`:
```bash
libtoolize --force        # Linux
glibtoolize --force       # Mac OS X
```

Then re-run the full bootstrap sequence:
```bash
aclocal -I m4 && autoheader && automake --add-missing && autoconf
cd plugins && aclocal -I m4 && autoheader && automake --add-missing && autoconf
```

## Key configure flags

| Flag | Default | Notes |
|---|---|---|
| `--enable-plugins` | yes | Disable on Mac if configure fails |
| `--enable-static` | yes | Produces statically linked binaries |
| `--enable-locking` | yes | File locking; disable on platforms without `flock`/`fcntl` |
| `--enable-crypt` | yes | Password hashing; use `--disable-crypt` then link `-lcrypto` on Mac |

## Architecture

### Binary targets

- **`hazel.cgi`** — storefront, routes CGI actions (ADD, VIEW, CHECKOUT, CONFIRM, FINISH, DETAIL, SERVE, LOGIN, etc.) by reading templates from the filesystem and rendering them through the HZML engine.
- **`ham.cgi`** — admin module, handles product import/export, order management, config editing, theme management.

Both binaries share a large set of source files (`cgi.c`, `client.c`, `hzml.c`, `store.c`, `products.c`, `rules.c`, etc.) and link against two internal static libraries:

- **`libhazel.la`** — `text.c` (Text/Stream buffer abstraction) and `variables.c` (the Var dictionary system).
- **`librxspencer.la`** — bundled Henry Spencer regex engine (`regex_main.c`, `regex_util.c`).

### Core data structure: `Var` (variables.h)

Everything in Hazel is stored as a `Var` — a doubly-linked list of named `Value` nodes. A `Var *` acting as the head of the list is called a *dictionary*. Values are dynamically typed (`TYPE_INT`, `TYPE_FLOAT`, `TYPE_STR`, `TYPE_BOOL`, `TYPE_TEXT`, `TYPE_VAR`, etc.) with automatic coercion via `var_as_*()`/`get_var_as_*()` macros.

### Global dictionaries (initialized in `hinit.c`)

All global state lives in these `Var *` globals:

| Global | Contains |
|---|---|
| `DICT_CONFIG` | `hazel.config` values |
| `DICT_SHOPPER` / `DICT_SHOPPER_RAW` | Current client session data (`%HZE_*` namespace) |
| `DICT_PRODUCTS` | Product catalog |
| `DICT_SELECTED` | Shopping cart (SKUIDs → quantities) |
| `DICT_URL` | URL templates (`%HZU_*` namespace) |
| `DICT_TOTALS` | Order totals (subtotal, tax, shipping, etc.) |
| `DICT_FIELDS` / `DICT_MIVS` | Parsed `field.rules` validation rules |
| `DICT_HAZEL` | Internal Hazel state (`%HZH_*` namespace) |
| `DICT_CURRENT_ORDER` | Order being processed |
| `DICT_OPTIONS` | Product options |
| `DICT_MATCHES` | Search results |

### HZML template engine (`hzml.c/h`)

HZML is Hazel's HTML-like tag-based template language. Templates are `.html` files containing `<Hazel-TagName/>` tags. `print_HZML_File()` (aliased as `print_template()`) renders a template to CGI output. Tags are registered via `register_HZML_function()` and dispatch through a table of `TagAction` function pointers (up to `MAX_HZML_TAG_DEFINITIONS = 100`).

Variable substitution in templates uses `%NAMESPACE_KEY` syntax — e.g., `%HZE_EMAIL`, `%HZH_VERSION`, `%HZU_ACTION_VIEW`.

### Plugin system (`plugins/`, `os.c/h`)

Plugins are shared libraries (`.so`/`.la`) loaded at startup via GNU libtool's `lt_dlopen`. Each plugin implements hook functions (`plugin_init`, `plugin_pre_action`, `plugin_post_action`, `plugin_read_products`, `plugin_order_finished`, etc.). Hooks return `PLUGIN_PASS` to continue polling other plugins, or `PLUGIN_HANDLED` to stop the chain. See `plugins/PLUGINS.txt` for the full hook reference.

To add a plugin: create a `.c` file, add it to `plugins/Makefile.am` following the `testplugin` pattern, and rebuild.

### Request lifecycle (`FLOW.txt`)

1. Global init (`Hazel_initialize()` in `hinit.c`)
2. CGI input parsing into `DICT_SHOPPER` / `DICT_INPUT`
3. Config file loading and validation
4. Plugin initialization
5. Client identification / session restoration (`client.c`, `state.c`)
6. Field rules validation (`rules.c`)
7. Cart filtering (if checkout action)
8. Action routing (`route_action()` in `hazel.c`)
9. Session write-back
10. Logging

### Config file

`hazel.config` (located in `CGI_DIR`) is the runtime configuration. The `store.c` module reads it into `DICT_CONFIG`. Key fields control timeouts, product limits, theme paths, email settings, payment gateway URLs, and feature flags.
