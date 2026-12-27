// Compiles a third-party library from source with ftlc, in place of the prebuilt .a file UBT names.
'use strict';
const fs = require('fs');
const os = require('os');
const path = require('path');
const { spawn, spawnSync } = require('child_process');

const recipes = JSON.parse(fs.readFileSync(path.join(__dirname, 'libs.json'), 'utf8'));
const cache = process.env.FTLC_UNREAL_LIBS || path.join(__dirname, '..', 'build', 'unreal-libs');

function sourcesOf(root, patterns) {
	const out = [];
	for (const p of patterns) {
		if (!p.includes('*')) { out.push(path.join(root, p)); continue; }
		const dir = path.join(root, path.dirname(p)), ext = path.extname(p);
		for (const f of fs.readdirSync(dir).sort()) if (f.endsWith(ext)) out.push(path.join(dir, f));
	}
	return out;
}

// Returns the ftlc objects of `lib` (a path to a .a file), or null when there is no recipe for it.
async function buildLib(ftlc, lib, engineSource) {
	const name = path.basename(lib), r = recipes[name];
	if (!r) return null;
	const stamp = JSON.stringify([r, fs.statSync(ftlc).mtimeMs]);
	const dir = path.join(cache, name.replace(/\.a$/, '')), done = path.join(dir, 'stamp');
	let root = path.join(engineSource, r.root);
	if (r.zip) {
		const unpacked = path.join(dir, 'src');
		if (!fs.existsSync(unpacked)) {
			fs.mkdirSync(unpacked, { recursive: true });
			const z = spawnSync('unzip', ['-q', '-o', path.join(root, r.zip), '-d', unpacked], { stdio: 'inherit' });
			if (z.status !== 0) throw new Error(`unzip ${r.zip} failed`);
		}
		root = unpacked;
	}
	const sources = sourcesOf(root, r.sources);
	const objects = sources.map(s => path.join(dir, path.basename(s) + '.o'));
	if (fs.existsSync(done) && fs.readFileSync(done, 'utf8') === stamp) return objects;
	fs.mkdirSync(dir, { recursive: true });
	const flags = r.flags.map(f => f.replace('{root}', root));
	let next = 0;
	const worker = async () => {
		while (next < sources.length) {
			const k = next++;
			const code = await new Promise(res => spawn(ftlc, ['-w', '-O3', ...flags, '-c', sources[k], '-o', objects[k]], { stdio: 'inherit' }).on('close', res));
			if (code !== 0) throw new Error(`${name}: cannot compile ${sources[k]}`);
		}
	};
	await Promise.all(os.cpus().map(worker));
	fs.writeFileSync(done, stamp);
	return objects;
}

module.exports = { buildLib };
