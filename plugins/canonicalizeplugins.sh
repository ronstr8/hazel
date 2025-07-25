#!/bin/sh

# (MEB: 20070915) Macs won't create .so.0 libs, just .0.  find out how to fix this.
# (JFS: 20091120) I added a -no-version flag to each plugin so the plugin would not 
# create a version file like plugin.0.so, instead it just creates a plugin.so file.
# This makes it much easier to parse the filename and create a canonical version.
# (MEB: 20100323) JFS fix wasn't working for non-macs.  More $ver code removed.

CANONICAL_HOST=$1

if [ -z "$CANONICAL_HOST" ]; then
	echo "no canonical host given" 
	exit
fi

for FN in .libs/*.so ; do
	echo "processing $FN"
	basename=$(basename $FN .so)
	ver=$(grep "return \"[0-9][0-9.]*\"" ${basename}.c  | sed -e "s/.*\"\([0-9.]*\)\".*/\1/")
	# if [ -z "$ver" ]; then
	#		basename=$(basename $FN .0)
	#		ver=$(grep "return \"[0-9][0-9.]*\"" ${basename}.c  | sed -e "s/.*\"\([0-9.]*\)\".*/\1/")
	# fi
	cp -v $FN $basename-$ver-$CANONICAL_HOST.so
done
