# Each case is compiled by build/stage2 (tools/bootstrap.sh makes it), run, and compared with its .expected file.
tests:
	- desc: "{matrix.case} at {matrix.opt} prints its expected output"
	  cmd: set -o pipefail; build/stage2 {matrix.opt} -w dats/cases/{matrix.case} -o {outputs.exe} && {outputs.exe} | diff - dats/cases/{matrix.case}.expected
	  timeout: 120s
	  matrix:
		case: [hello.c, edge.c, fnptr.c, language.cpp, library.cpp]
		opt: ["-O0", "-O3"]
