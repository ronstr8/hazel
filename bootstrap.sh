#!/bin/bash
# Regenerate all autotools-derived files from the hand-maintained sources
# (configure.ac, Makefile.am, version.h.in, acinclude.m4).
# Run this after changes to any of those files, or after make distclean.
# Requires: autoconf >= 2.71, automake >= 1.14, libtool >= 2.2

set -xe

autoreconf -fi
