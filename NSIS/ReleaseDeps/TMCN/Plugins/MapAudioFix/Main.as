void OnLoadCallback(CMwNod@ nod)
{
	auto deco = cast<CGameCtnDecoration>(nod);
	if (deco is null || deco.CollectionId_Text != "Stadium256") {
		return;
	}

	if (deco.DecoAudio is null) {
		error("Decoration audio is null!");
		return;
	}

	auto fidDecorationAudio = Fids::GetGame("GameData/Stadium/GameCtnDecorationMood/Common.DecorationAudio.Gbx");
	if (fidDecorationAudio is null) {
		error("Unable to find proper decoration audio fid!");
		return;
	}

	CGameCtnDecorationAudio@ decoAudio = cast<CGameCtnDecorationAudio>(fidDecorationAudio.Nod);

	if (decoAudio is null) {
		@decoAudio = cast<CGameCtnDecorationAudio>(Fids::Preload(fidDecorationAudio));
	}

	if (decoAudio is null) {
		error("Unable to preload proper decoration audio nod!");
		return;
	}

	@deco.DecoAudio = decoAudio;
}

void Main()
{
	RegisterLoadCallback(0x03038000); // CGameCtnDecoration
}
