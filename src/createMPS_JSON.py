# Create JSON MPS entries

import re

template = """  "MPS:chkLOLO:XX": {
    "access": "rw",
    "addr_width": 0,
    "base_addr":  1300,
    "data_width": 32,
    "sign": "unsigned"
  },
  "MPS:chkLO:XX": {
    "access": "rw",
    "addr_width": 0,
    "base_addr": 1316,
    "data_width": 32,
    "sign": "unsigned"
  },
  "MPS:chkHI:XX": {
    "access": "rw",
    "addr_width": 0,
    "base_addr": 1332,
    "data_width": 32,
    "sign": "unsigned"
  },
  "MPS:chkHIHI:XX": {
    "access": "rw",
    "addr_width": 0,
    "base_addr": 1348,
    "data_width": 32,
    "sign": "unsigned"
  },
  "MPS:chkDiscrete:XX": {
    "access": "rw",
    "addr_width": 0,
    "base_addr": 1364,
    "data_width": 8,
    "sign": "unsigned"
  },
  "MPS:discreteGood:XX": {
    "access": "rw",
    "addr_width": 0,
    "base_addr": 1380,
    "data_width": 8,
    "sign": "unsigned"
  },
  "MPS:firstFaultLOLO:XX": {
    "access": "r",
    "addr_width": 0,
    "base_addr":  1396,
    "data_width": 32,
    "sign": "unsigned"
  },
  "MPS:firstFaultLO:XX": {
    "access": "r",
    "addr_width": 0,
    "base_addr": 1412,
    "data_width": 32,
    "sign": "unsigned"
  },
  "MPS:firstFaultHI:XX": {
    "access": "r",
    "addr_width": 0,
    "base_addr": 1428,
    "data_width": 32,
    "sign": "unsigned"
  },
  "MPS:firstFaultHIHI:XX": {
    "access": "r",
    "addr_width": 0,
    "base_addr": 1444,
    "data_width": 32,
    "sign": "unsigned"
  },
  "MPS:firstFaultDiscrete:XX": {
    "access": "r",
    "addr_width": 0,
    "base_addr": 1460,
    "data_width": 8,
    "sign": "unsigned"
  },
  "MPS:firstFaultSeconds:XX": {
    "access": "r",
    "addr_width": 0,
    "base_addr": 1476,
    "data_width": 32,
    "sign": "unsigned"
  },
  "MPS:firstFaultTicks:XX": {
    "access": "r",
    "addr_width": 0,
    "base_addr": 1492,
    "data_width": 32,
    "sign": "unsigned"
  },
  "MPS:status:XX": {
    "access": "r",
    "addr_width": 0,
    "base_addr": 1508,
    "data_width": 32,
    "sign": "unsigned"
  },
"""

lines=template.splitlines()
for mpsOutput in range(1,5):
    for  line in lines:
        if (re.search(":XX.*{", line)):
            line = re.sub(":XX", ":%02d" % mpsOutput, line)
        elif (re.search("base_addr", line)):
            num=int(re.search("[0-9]+", line).group(0))
            line = re.sub("[0-9]+", "%2d" % (num + mpsOutput - 1), line)
        print(line)
