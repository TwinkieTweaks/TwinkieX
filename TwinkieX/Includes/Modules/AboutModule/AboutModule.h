#pragma once
#include <Modules/IModule.h>

class AboutModule : public IModule
{
	bool AboutWindowVisible = false;

	static void RenderVersions();
	static void RenderPaths();
	static void RenderSupportMenu();
	static void RenderLicensesMenu();
public:
	AboutModule() = delete;
	AboutModule(TwinkTrackmania& Twinkie, ILoggert& Loggert);

	virtual ~AboutModule();
	virtual void RenderInterface() override;
	virtual void RenderMenu() override;
};
