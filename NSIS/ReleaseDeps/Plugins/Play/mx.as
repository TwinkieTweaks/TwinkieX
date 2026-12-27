void PlayMxAsync(ref@ r)
{
	auto params = cast<PlayParams>(r);

	// Make sure we support this game
	if (ManiaExchange::Site() == "") {
		ShowError("Play URLs for ManiaExchange are not supported on this game.");
		return;
	}

	// Make sure this is actually an MX ID
	int id;
	if (!Text::TryParseInt(params.m_id, id)) {
		ShowError("ManiaExchange ID is not a valid number.");
		return;
	}

	// See if we have a secret string
	string secret = params.m_query.Get("secret");

#if TMNEXT
	// Setup map info URL with optional secret
	string infoPath = "/api/maps/?fields=MapType&id=" + id;
	if (secret != "") {
		infoPath += "&secret=" + Net::UrlEncode(secret);
	}
#else
	string infoPath = "/api/tracks?fields=TrackId&id=" + id;
#endif

	// Find map type from map info results
	auto req = Net::HttpRequest("https://" + ManiaExchange::Site() + infoPath);
	await(req.Start());
	auto jsRes = req.Json();
	if (jsRes.GetType() != Json::Type::Object) {
		ShowError("ManiaExchange API did not respond as expected. (Error 1)");
		return;
	}

	auto jsResults = jsRes.Get("Results");
	if (jsResults is null || jsResults.GetType() != Json::Type::Array) {
		ShowError("ManiaExchange API did not respond as expected. (Error 2)");
		return;
	}

	if (jsResults.Length == 0) {
		ShowError("Map ID " + id + " does not exist on ManiaExchange, or it may be hidden.");
		return;
	}

#if TMNEXT
	auto jsMap = jsResults[0];
	if (jsMap.GetType() != Json::Type::Object) {
		ShowError("ManiaExchange API did not respond as expected. (Error 3)");
		return;
	}

	auto jsMapType = jsMap.Get("MapType");
	if (jsMapType is null || jsMapType.GetType() != Json::Type::String) {
		ShowError("ManiaExchange API did not respond as expected. (Error 4)");
		return;
	}

	// ManiaExchange does not return the *full* type
	string mapType = "TrackMania\\" + string(jsMapType);

	// Setup map download URL with optional secret
	string mapUrl = "https://" + ManiaExchange::Site() + "/mapgbx/" + id;
	if (secret != "") {
		mapUrl += "?guid=" + Net::UrlEncode(secret);
	}

	Play(mapUrl, mapType);
#else
	Play("https://" + ManiaExchange::Site() + "/trackgbx/" + id);
#endif
}

namespace ManiaExchange
{
	string Site()
	{
#if TMNEXT
		return "trackmania.exchange";
#elif TMU
		return "united.tm-exchange.com";
#elif ESWC
		return "nations.tm-exchange.com";
#elif TMS
		return "sunrise.tm-exchange.com";
#elif TMO || TM1
		return "original.tm-exchange.com";
#else
		return "";
#endif
	}

	string IdFromUrl(const string &in url)
	{
#if TMNEXT
		auto match = Regex::Match(url, "^https?://(?:www\\.)?trackmania\\.exchange/(?:maps|mapshow|mapgbx|s/tr|tracks/view)/(\\d+)(?:[/?&#].*)?");
#else
		if (Site() == "") {
			return "";
		}
		auto match = Regex::Match(url, "^https?://" + Site().Replace(".", "\\.") + "/(?:trackshow/|trackgbx/|tracks/view/|s/tr/|.*[?&]id=)(\\d+)(?:[/?&#].*)?");
#endif
		return match.Length >= 2 ? match[1] : "";
	}
}
