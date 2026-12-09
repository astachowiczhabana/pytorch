# Owner(s): ["module: intel"]
import pathlib
import sys

from test_xpu import TestXpu, TestXpuOpsXPU  # noqa: F401

import torch
from torch.testing._internal.common_utils import IS_WINDOWS, run_tests


if torch.xpu.is_available():
    # test_accelerator.py generates TestAcceleratorXPU only when XPU is
    # available (instantiate_device_type_tests queries torch.xpu.is_available()
    # at import time), and importing test_accelerator unconditionally would
    # call its own sys.exit() on a host with no accelerator at all. Guarding
    # on the same availability check test_accelerator.py itself uses keeps
    # this import safe everywhere test_xpu's own classes are.
    from test_accelerator import TestAcceleratorXPU  # noqa: F401


REPO_ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO_ROOT))

from tools.stats.import_test_stats import get_disabled_tests


sys.path.remove(str(REPO_ROOT))

if __name__ == "__main__":
    if torch.xpu.is_available() and not IS_WINDOWS:
        get_disabled_tests(".")

        torch._C._accelerator_setAllocatorSettings("expandable_segments:True")
        TestXpu.expandable_segments = True

        run_tests()
