#pragma once
#include <Windows.h>

namespace Gecko::ProtocolUrl
{
	void QueueFromCommandLine();
	void QueueFromMessage(const COPYDATASTRUCT* Message);
	void Deliver();
}
