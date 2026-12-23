#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# The hash of what a sketch is built from (sketches/NAME, sketches/common, parts/*.h, and the sketches its SCENES names), names and contents:
# tools/sketch_install.sh writes it beside the installer it keeps, tools/preview_sketch.sh compares before putting it back.
# sketches/sk_hash.sh NAME   (from the repository's top)
set -euo pipefail
{ find "sketches/$1" $(sed "s|[^ ]*|sketches/&|g" "sketches/$1/SCENES" 2>/dev/null) sketches/common -type f; ls parts/*.h; } | LC_ALL=C sort | xargs sha256sum | sha256sum | cut -c1-64
