Changes in NanoVG (nanovg_d3d, Direct3D 9 and 11 port):
- TwinkieX/Includes/Vendor/nanovg/src/nanovg.h: functions are exported with NANOVG_API, for C++ modules
- TwinkieX/Includes/Vendor/nanovg/src/nanovg_d3d9.h: D3D9nvg__renderTriangles takes fringe like nanovg.c expects, and passes it to D3D9nvg__convertPaint
- TwinkieX/Includes/Vendor/nanovg/src/nanovg_d3d9.h: the vertex buffer and vertex declaration are only released when they exist
- TwinkieX/Includes/Vendor/nanovg/src/nanovg_d3d9.h: disables C4018 and C4100
- TwinkieX/Includes/Vendor/nanovg/src/nanovg_d3d9.cpp: added, compiles the Direct3D 9 implementation
- TwinkieX/Includes/Vendor/nanovg/src/nanovg_d3d11.cpp: includes pch.h first
- TwinkieX/Includes/Vendor/nanovg/src/nanovg_d3d11.h: disables C4201, C4777 and C4100
