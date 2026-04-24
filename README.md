# 🌟 Hazel

A C-based e-commerce CGI application from the 90's, with capable shipping and tax rules and a page templating system.. Hazel runs as a pair of CGI binaries — `hazel.cgi` (the customer storefront) and `ham.cgi` (the Hazel Administration Module) — deployed directly to a web server.

## 🛠️ Building

```bash
./bootstrap.sh        # first time, or after editing configure.ac / Makefile.am
./configure && make
```

On macOS, add `--disable-plugins` to the configure line.

## 📖 History

Hazel began as the flagship product of Netsville. I'm not sure anyone else is using it now, but we did open source it quite some time ago, so I suppose there's no harm putting it up here. Probably as a warning. This was my first and only big C project, and I nursed it like a mutant baby.

