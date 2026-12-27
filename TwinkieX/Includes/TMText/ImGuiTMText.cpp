#include "pch.h"

#include "ImGuiTMText.h"
#include <imgui/imgui_internal.h>

namespace ImGui
{
	bool FormatState::ApplyFormatSpecifier(const TrackmaniaText::FormatSpecifier& Specifier)
	{
		using namespace TrackmaniaText;

		switch (Specifier.Type)
		{
		case FormatSpecifierType_Bold:
			this->Bold = !this->Bold;
			break;
		case FormatSpecifierType_Italic:
			this->Italic = !this->Italic;
			break;
		case FormatSpecifierType_ForceUpper:
			this->ForceUpper = !this->ForceUpper;
			break;
		case FormatSpecifierType_Shadow:
			this->Shadow = !this->Shadow;
			break;
		case FormatSpecifierType_Narrow:
			this->Narrow = true;
			this->Wide = false;
			break;
		case FormatSpecifierType_Wide:
			this->Narrow = false;
			this->Wide = true;
			break;
		case FormatSpecifierType_ResetWidth:
			this->Narrow = false;
			this->Wide = false;
			break;
		case FormatSpecifierType_Color:
		{
			uint32_t Channels[3] = {};
			for (size_t Channel = 0; Channel < 3; Channel++)
			{
				size_t CharIdx = Channel + 1;
				char Char = CharIdx < Specifier.Code.length() ? Specifier.Code[CharIdx] : '0';
				uint32_t Nibble = 0;
				if (Char >= '0' and Char <= '9') Nibble = (uint32_t)(Char - '0');
				else if (Char >= 'a' and Char <= 'f') Nibble = (uint32_t)(Char - 'a' + 10);
				else if (Char >= 'A' and Char <= 'F') Nibble = (uint32_t)(Char - 'A' + 10);
				Channels[Channel] = Nibble * 17;
			}
			this->Color = IM_COL32(Channels[0], Channels[1], Channels[2], 255);
			break;
		}
		default:
			return false;
		}

		return true;
	}

	FormatGroup& GetFormatGroup()
	{
		static FormatGroup Group;
		return Group;
	}

	void BeginFormattingGroup()
	{
		GetFormatGroup() = {};
		GetFormatGroup().Active = true;
	}

	void EndFormattingGroup()
	{
		GetFormatGroup() = {};
	}

	static ImVec2 FormattedCharSize(const FormatState& State, const char* Text, const char* End)
	{
		ImVec2 Size = GetFont()->CalcTextSizeA(GetFontSize(), FLT_MAX, 0.0f, Text, End);
		if (State.Wide) Size.x *= 1.5f;
		if (State.Narrow) Size.x *= 0.7f;
		if (State.Bold) Size.x += 1.0f;
		return Size;
	}

	static void DrawFormattedChar(const FormatState& State, const ImVec2& Pos, uint32_t Color, const char* Text, const char* End)
	{
		ImDrawList* DrawList = GetWindowDrawList();
		float Scale = State.Wide ? 1.5f : State.Narrow ? 0.7f : 1.0f;
		float Slant = State.Italic ? 0.2f : 0.0f;
		float Baseline = Pos.y + GetFontSize() * 0.8f;

		int First = DrawList->VtxBuffer.Size;
		DrawList->AddText(GetFont(), GetFontSize(), Pos, Color, Text, End, 0.0f, nullptr, true);
		if (State.Bold) DrawList->AddText(GetFont(), GetFontSize(), ImVec2(Pos.x + 1.0f, Pos.y), Color, Text, End, 0.0f, nullptr, true);

		for (int Idx = First; Idx < DrawList->VtxBuffer.Size; Idx++)
		{
			ImVec2& Vertex = DrawList->VtxBuffer[Idx].pos;
			Vertex.x = Pos.x + (Vertex.x - Pos.x) * Scale + (Baseline - Vertex.y) * Slant;
		}
	}

	void TextTrackmania(const char* Text, TrackmaniaText::TextSyntax Syntax)
	{
		using namespace TrackmaniaText;

		FormatSpecifierSearchResult Found = FindAllFormatSpecifiers(Text, Syntax);
		const uint32_t DefaultColor = GetColorU32(ImGuiCol_Text);

		FormatState State;
		State.Color = DefaultColor;
		std::vector<FormatState> StateStack;

		const ImVec2 Start = GetCursorScreenPos();
		const float LineHeight = GetTextLineHeight();
		ImVec2 Pos = Start;
		float Width = 0.0f;

		const char* Char = Found.OriginalText.c_str();
		const char* End = Char + Found.OriginalText.length();
		auto Specifier = Found.begin();

		while (true)
		{
			for (; Specifier != Found.end() and Specifier->Idx <= (size_t)(Char - Found.OriginalText.c_str()); ++Specifier)
			{
				if (State.ApplyFormatSpecifier(*Specifier)) continue;
				if (Specifier->Type == FormatSpecifierType_ResetColor) State.Color = DefaultColor;
				else if (Specifier->Type == FormatSpecifierType_ResetAll)
				{
					State = {};
					State.Color = DefaultColor;
				}
				else if (Specifier->Type == FormatSpecifierType_BracketBegin) StateStack.push_back(State);
				else if (Specifier->Type == FormatSpecifierType_BracketEnd and !StateStack.empty())
				{
					State = StateStack.back();
					StateStack.pop_back();
				}
			}
			if (Char >= End) break;

			if (*Char == '\n')
			{
				Pos = ImVec2(Start.x, Pos.y + LineHeight);
				Char++;
				continue;
			}

			unsigned int Code = 0;
			int Length = ImTextCharFromUtf8(&Code, Char, End);
			if (State.ForceUpper and Code < 0x10000) Code = (unsigned int)(uintptr_t)CharUpperW((LPWSTR)(uintptr_t)Code);

			char Encoded[5] = {};
			ImTextCharToUtf8(Encoded, Code);
			const char* EncodedEnd = Encoded + strlen(Encoded);

			if (State.Shadow) DrawFormattedChar(State, ImVec2(Pos.x + 1.0f, Pos.y + 1.0f), IM_COL32(0, 0, 0, 255), Encoded, EncodedEnd);
			DrawFormattedChar(State, Pos, State.Color, Encoded, EncodedEnd);

			Pos.x += FormattedCharSize(State, Encoded, EncodedEnd).x;
			Width = (std::max)(Width, Pos.x - Start.x);
			Char += (std::max)(Length, 1);
		}

		Dummy(ImVec2(Width, Pos.y - Start.y + LineHeight));
	}
}
