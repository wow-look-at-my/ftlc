// Compiles a third-party library from source with ftlc, in place of the
// prebuilt .a file UBT names.
'use strict';
const crypto = require('crypto');
const fs = require('fs');
const os = require('os');
const path = require('path');
const { spawn, spawnSync } = require('child_process');

const recipes = JSON.parse(fs.readFileSync(path.join(__dirname, 'libs.json'), 'utf8'));
const config = path.join(__dirname, 'config');
const cache = process.env.FTLC_UNREAL_LIBS || path.join(__dirname, '..', 'build', 'unreal-libs');

const sha256 = data => crypto.createHash('sha256').update(data).digest('hex');

function run(cmd, args, what) {
	const r = spawnSync(cmd, args, { stdio: ['ignore', 'inherit', 'inherit'] });
	if (r.error) throw r.error;
	if (r.status !== 0) throw new Error(`${what} failed`);
}

function sourcesOf(root, patterns, exclude = []) {
	const out = [];
	for (const p of patterns) {
		if (!p.includes('*')) { out.push(p); continue; }
		const dir = path.dirname(p), ext = path.extname(p);
		for (const f of fs.readdirSync(path.join(root, dir)).sort()) {
			const file = path.join(dir, f);
			if (f.endsWith(ext) && !exclude.includes(file)) out.push(file);
		}
	}
	return out;
}

// Returns the path of the archive in the cache. A file with another hash is an error and is not kept.
function download(name, { url, sha256: want }) {
	if (!want) throw new Error(`${name}: the recipe has a url but no sha256`);
	const file = path.join(cache, 'download', `${want.slice(0, 12)}-${path.basename(url)}`);
	if (fs.existsSync(file) && sha256(fs.readFileSync(file)) === want) return file;
	fs.mkdirSync(path.dirname(file), { recursive: true });
	const part = `${file}.${process.pid}`;
	run('curl', ['-sSfL', '-o', part, url], `${name}: download of ${url}`);
	const got = sha256(fs.readFileSync(part));
	if (got !== want) {
		fs.unlinkSync(part);
		throw new Error(`${name}: ${url} has the SHA-256 ${got}, and the recipe wants ${want}`);
	}
	fs.renameSync(part, file);
	return file;
}

// Returns the source folder of a recipe. Recipes with the same archive share one unpacked copy.
function sourceRoot(name, r, engineSource) {
	if (!r.archives && !r.url) return path.join(engineSource, r.root);
	const archives = r.url ? [download(name, r)] : r.archives.map(a => path.join(engineSource, a));
	const patches = (r.patches || []).map(p => path.join(engineSource, p));
	const id = sha256([r.sha256 || archives.map(a => `${a}:${fs.statSync(a).size}`), ...patches.map(p => fs.readFileSync(p))].join());
	const unpacked = path.join(cache, 'src', `${path.basename(archives[0])}-${id.slice(0, 12)}`);
	if (!fs.existsSync(unpacked)) {
		const part = `${unpacked}.${process.pid}`;
		fs.mkdirSync(part, { recursive: true });
		for (const a of archives) {
			if (a.endsWith('.zip')) run('unzip', ['-q', '-o', a, '-d', part], `unzip ${a}`);
			else run('tar', ['-xf', a, '-C', part], `tar -xf ${a}`);
		}
		for (const p of patches) run('patch', ['-s', '-p0', '-d', path.join(part, r.top || ''), '-i', p], `patch ${p}`);
		// Another link can unpack the same archive at the same time. The first one to finish wins.
		try { fs.renameSync(part, unpacked); } catch (e) {
			if (!fs.existsSync(unpacked)) throw e;
			fs.rmSync(part, { recursive: true });
		}
	}
	return path.join(unpacked, r.top || '');
}

// The kernel's own headers, which Epic's sysroot also carries. ftlc has no copy of most of them. Only these
// folders are visible, so the host's C library headers never mix with ftlc's.
function kernelHeaders() {
	const dir = path.join(__dirname, '..', 'build', 'kernel-headers');
	const from = { linux: '/usr/include/linux', 'asm-generic': '/usr/include/asm-generic', asm: '/usr/include/x86_64-linux-gnu/asm' };
	fs.mkdirSync(dir, { recursive: true });
	for (const [name, target] of Object.entries(from)) {
		if (!fs.existsSync(target)) throw new Error(`no ${target}: install the kernel headers (linux-libc-dev)`);
		try { fs.symlinkSync(target, path.join(dir, name)); } catch (e) { if (e.code !== 'EEXIST') throw e; }
	}
	return dir;
}

function filesUnder(dir) {
	return fs.readdirSync(dir, { withFileTypes: true }).sort((a, b) => a.name < b.name ? -1 : 1)
		.flatMap(e => e.isDirectory() ? filesUnder(path.join(dir, e.name)) : [path.join(dir, e.name)]);
}

// Returns {name, dir, stamp, units: [{source, object, flags}]} for a path to a .a file, or null when it has no recipe.
function planLib(ftlc, lib, engineSource) {
	const name = path.basename(lib), r = recipes[name];
	if (!r) return null;
	engineSource = path.resolve(engineSource);
	const dir = path.join(cache, name.replace(/\.a$/, ''));
	const groups = [{ sources: r.sources, exclude: r.exclude }, ...(r.groups || [])];
	const root = groups.some(g => g.sources.length) ? sourceRoot(name, r, engineSource) : '';
	// "{libfoo.a}" is the source folder of another recipe.
	const expand = f => f.replace('{root}', root).replace('{engine}', engineSource).replace('{config}', config)
		.replace('{kernel}', () => kernelHeaders())
		.replace(/\{(\w+\.a)\}/, (_, other) => sourceRoot(other, recipes[other], engineSource));
	const units = groups.flatMap((g, k) => {
		const flags = [...(r.flags || []), ...(g.flags || [])].map(expand);
		// A source in {config} replaces code that Epic ships only as a binary.
		return sourcesOf(root, g.sources, g.exclude).map(s => ({
			source: s.startsWith('{config}') ? expand(s) : path.join(root, s),
			object: path.join(dir, (k ? k + '_' : '') + s.replace(/^\{config\}\//, '').replace(/[\\/]/g, '_') + '.o'),
			flags,
		}));
	});
	const configs = [...new Set(JSON.stringify(r).match(/\{config\}\/[^"\/]+/g) || [])]
		.flatMap(f => filesUnder(expand(f))).map(f => sha256(fs.readFileSync(f)));
	return { name, dir, units, stamp: JSON.stringify([r, configs, fs.statSync(ftlc).mtimeMs]) };
}

const compileArgs = u => ['-w', '-O3', ...u.flags, '-c', u.source, '-o', u.object];

// Returns the ftlc objects of `lib` (a path to a .a file), or null when there is no recipe for it.
async function buildLib(ftlc, lib, engineSource) {
	const plan = planLib(ftlc, lib, engineSource);
	if (!plan) return null;
	const { name, dir, units, stamp } = plan;
	const objects = units.map(u => u.object), done = path.join(dir, 'stamp');
	if (!units.length || fs.existsSync(done) && fs.readFileSync(done, 'utf8') === stamp) return objects;
	fs.mkdirSync(dir, { recursive: true });
	let next = 0;
	const worker = async () => {
		while (next < units.length) {
			const u = units[next++];
			const code = await new Promise((res, rej) => spawn(ftlc, compileArgs(u), { stdio: 'inherit' }).on('error', rej).on('close', res));
			if (code !== 0) { next = units.length; throw new Error(`${name}: cannot compile ${u.source}`); }
		}
	};
	await Promise.all(os.cpus().map(worker));
	fs.writeFileSync(done, stamp);
	return objects;
}

// Prints the objects of each library, one in a line. The cache can also hold objects of an older recipe: only this list is right.
function list(engineSource, libs) {
	for (const lib of libs) {
		const plan = planLib(process.execPath, lib, engineSource);
		if (!plan) throw new Error(`${lib}: libs.json has no recipe`);
		for (const { object } of plan.units) {
			if (!fs.existsSync(object)) throw new Error(`${plan.name}: ${object} is not built`);
			console.log(object);
		}
	}
}

module.exports = { buildLib, kernelHeaders, planLib, compileArgs };

if (require.main === module) {
	const [command, engineSource, ...libs] = process.argv.slice(2);
	if (command !== 'list' || !libs.length) {
		console.error('usage: build_lib.js list <Engine/Source> <library>...');
		process.exit(2);
	}
	list(engineSource, libs);
}
