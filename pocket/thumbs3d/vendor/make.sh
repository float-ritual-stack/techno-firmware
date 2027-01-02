#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# vendor/three.js again: the parts of three.js (MIT, LICENSE) that scene.js uses, in one small file. Needs npm.   pocket/thumbs3d/vendor/make.sh
set -euo pipefail
cd "$(dirname "$0")"
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
(cd "$T" && npm init -y >/dev/null && npm i --silent three@0.188.0 esbuild@0.25.0)
echo 'export { Group, InstancedBufferAttribute, InstancedBufferGeometry, BufferAttribute, CanvasTexture, Color, Matrix3, Mesh, PerspectiveCamera, PlaneGeometry, Quaternion, Scene, ShaderMaterial, Vector2, Vector3, WebGLRenderer, AdditiveBlending, NormalBlending, DoubleSide } from "three";' > "$T/in.js"
(cd "$T" && npx esbuild in.js --bundle --minify --format=esm --target=safari16 --legal-comments=inline --outfile=three.js --log-level=error)
cp "$T/three.js" three.js; cp "$T/node_modules/three/LICENSE" LICENSE; ls -l three.js
