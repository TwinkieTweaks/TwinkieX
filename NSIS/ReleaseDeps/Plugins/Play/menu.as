string g_input;

void RenderMenu()
{
	if (UI::BeginMenu("\\$9f9" + Icons::Play + "\\$z Play a map")) {
		UI::SetNextItemWidth(260);
		bool pressedEnter = false;
		g_input = UI::InputText("##Play", g_input, pressedEnter, UI::InputTextFlags::EnterReturnsTrue);
		UI::SameLine();
		if ((UI::Button("Play") || pressedEnter) && g_input != "") {
			PlayInput(g_input.Trim());
			g_input = "";
			UI::CloseCurrentPopup();
		}
		UI::TextDisabled(ManiaExchange::Site() + " map ID or link, or map file link");
		UI::EndMenu();
	}
}

void PlayInput(const string &in input)
{
	if (!input.StartsWith("https://") && !input.StartsWith("http://")) {
		OnProtocolUrl(input);
		return;
	}

	string id = ManiaExchange::IdFromUrl(input);
	if (id != "") {
		OnProtocolUrl("mx/" + id);
		return;
	}

	startnew(PlayUrlAsync, input);
}

void PlayUrlAsync(const string &in url)
{
#if TMNEXT
	if (GetApp().Editor !is null) {
		ShowError("You are currently in the editor. Please make sure you save your work first!");
		return;
	}
	Play(url, "TrackMania\\TM_Race");
#else
	Play(url);
#endif
}
