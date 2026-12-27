#pragma once
#include <Modules/IModule.h>
#include <Gecko/Awaitable.h>

namespace TwinkModules
{
	void Register(IModule* Module, bool BuiltIn);
	bool IsBuiltIn(IModule* Module);
	void Tick(float DeltaMs);
	void RenderEarly();
	void SimulationStep();
	void RunContextTick(Gecko::RunContext Context);
	bool KeyPress(bool Down, int Key);
	bool MouseButton(bool Down, int Button, int X, int Y);
	void MouseMove(int X, int Y);
	bool MouseWheel(int X, int Y);
	bool ProtocolUrl(const std::string& Id, const std::string& Path);
	void NodLoaded(CMwNod* Nod, uint32_t ClassId);
	void SaveSettings();
	void Destroy();
	IModule* SetCurrent(IModule* Module);
}
