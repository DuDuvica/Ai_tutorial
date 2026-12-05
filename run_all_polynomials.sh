#!/usr/bin/env bash

set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$script_dir"

root -l -b -q \
	-e '.L TLVUtils.cxx' \
	-e '.L AIZ.C' \
	-e 'test = false;' \
	-e 'override = false;' \
	-e 'applySagittaBias = true;' \
	-e 'appendPolynomialOutputs = false;' \
	-e 'FiducialCut = false;' \
	-e 'FiducialCutEtaonly = false;' \
	-e 'FiducialCutCCCF = false;' \
	-e 'FiducialCutCFonly = false;' \
	-e 'AIZ(false, 0);' #\
#	-e 'AIZ(false, 1);' \
#	-e 'AIZ(false, 2);' \
#	-e 'AIZ(false, 3);' \
#	-e 'AIZ(false, 4);' \
#	-e 'AIZ(false, 5);' \
#	-e 'AIZ(false, 6);' \
#	-e 'AIZ(false, 7);'