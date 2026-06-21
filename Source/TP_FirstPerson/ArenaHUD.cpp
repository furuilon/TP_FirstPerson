// Arena Deathmatch - all gameplay UI drawn in C++ on the HUD canvas.

#include "ArenaHUD.h"
#include "TP_FirstPersonCharacter.h"
#include "HealthComponent.h"
#include "SurvivalGameState.h"
#include "SurvivalPlayerState.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

ATP_FirstPersonCharacter* AArenaHUD::GetOwningCharacter() const
{
	return PlayerOwner ? Cast<ATP_FirstPersonCharacter>(PlayerOwner->GetPawn()) : nullptr;
}

ASurvivalGameState* AArenaHUD::GetArenaGameState() const
{
	return GetWorld() ? GetWorld()->GetGameState<ASurvivalGameState>() : nullptr;
}

void AArenaHUD::DrawShadowedText(const FString& Text, const FLinearColor& Color, float X, float Y, UFont* Font, float Scale)
{
	if (!Font)
	{
		Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	}
	DrawText(Text, FLinearColor(0.f, 0.f, 0.f, Color.A), X + 1.f, Y + 1.f, Font, Scale, false);
	DrawText(Text, Color, X, Y, Font, Scale, false);
}

void AArenaHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	ATP_FirstPersonCharacter* Char = GetOwningCharacter();
	ASurvivalGameState* GS = GetArenaGameState();

	DrawDamageVignette(Char);
	DrawCrosshair();
	DrawHitMarker(Char);
	DrawHealthBar(Char);
	DrawScoreInfo(GS);
	DrawScoreboard(GS);
	DrawMatchOver(GS);
}

void AArenaHUD::DrawDamageVignette(ATP_FirstPersonCharacter* Char)
{
	if (!Char || !GetWorld())
	{
		return;
	}

	const float T = GetWorld()->GetTimeSeconds() - Char->LastDamagedTime;
	if (T >= 0.f && T < 0.4f)
	{
		const float Alpha = (1.f - (T / 0.4f)) * 0.45f;
		DrawRect(FLinearColor(0.75f, 0.f, 0.f, Alpha), 0.f, 0.f, Canvas->SizeX, Canvas->SizeY);
	}
}

void AArenaHUD::DrawCrosshair()
{
	const float CX = Canvas->SizeX * 0.5f;
	const float CY = Canvas->SizeY * 0.5f;
	const FLinearColor Col(1.f, 1.f, 1.f, 0.75f);
	const float Gap = 5.f;
	const float Len = 9.f;

	DrawLine(CX - Gap - Len, CY, CX - Gap, CY, Col, 1.6f);
	DrawLine(CX + Gap, CY, CX + Gap + Len, CY, Col, 1.6f);
	DrawLine(CX, CY - Gap - Len, CX, CY - Gap, Col, 1.6f);
	DrawLine(CX, CY + Gap, CX, CY + Gap + Len, Col, 1.6f);
}

void AArenaHUD::DrawHitMarker(ATP_FirstPersonCharacter* Char)
{
	if (!Char || !GetWorld())
	{
		return;
	}

	const float T = GetWorld()->GetTimeSeconds() - Char->LastHitConfirmedTime;
	if (T < 0.f || T > 0.18f)
	{
		return;
	}

	const float CX = Canvas->SizeX * 0.5f;
	const float CY = Canvas->SizeY * 0.5f;
	const FLinearColor Col(1.f, 0.25f, 0.2f, 1.f);
	const float In = 5.f;
	const float Out = 12.f;

	DrawLine(CX - Out, CY - Out, CX - In, CY - In, Col, 2.f);
	DrawLine(CX + In, CY - In, CX + Out, CY - Out, Col, 2.f);
	DrawLine(CX - Out, CY + Out, CX - In, CY + In, Col, 2.f);
	DrawLine(CX + In, CY + In, CX + Out, CY + Out, Col, 2.f);
}

void AArenaHUD::DrawHealthBar(ATP_FirstPersonCharacter* Char)
{
	float Percent = 0.f;
	int32 HP = 0;
	int32 MaxHP = 100;
	if (Char && Char->GetHealthComponent())
	{
		Percent = Char->GetHealthComponent()->GetHealthPercent();
		HP = FMath::CeilToInt(Char->GetHealthComponent()->Health);
		MaxHP = FMath::CeilToInt(Char->GetHealthComponent()->MaxHealth);
	}

	const float W = 320.f;
	const float H = 26.f;
	const float X = 40.f;
	const float Y = Canvas->SizeY - 70.f;

	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), X - 3.f, Y - 3.f, W + 6.f, H + 6.f);
	DrawRect(FLinearColor(0.15f, 0.15f, 0.15f, 0.7f), X, Y, W, H);

	const FLinearColor FillColor = Percent > 0.4f ? FLinearColor(0.2f, 0.85f, 0.25f, 0.95f) : FLinearColor(0.9f, 0.2f, 0.15f, 0.95f);
	DrawRect(FillColor, X, Y, W * FMath::Clamp(Percent, 0.f, 1.f), H);

	DrawShadowedText(FString::Printf(TEXT("HP  %d / %d"), HP, MaxHP), FLinearColor::White, X + 8.f, Y + 3.f, GEngine ? GEngine->GetMediumFont() : nullptr, 1.f);
}

void AArenaHUD::DrawScoreInfo(ASurvivalGameState* GS)
{
	APlayerController* PC = PlayerOwner;
	ASurvivalPlayerState* PS = PC ? PC->GetPlayerState<ASurvivalPlayerState>() : nullptr;

	const int32 Score = PS ? PS->ArenaScore : 0;
	const int32 Streak = PS ? PS->Killstreak : 0;
	const int32 Target = GS ? GS->TargetScore : 200;
	const int32 Enemies = GS ? GS->EnemiesAlive : 0;

	DrawShadowedText(FString::Printf(TEXT("SCORE  %d / %d"), Score, Target), FLinearColor(1.f, 0.95f, 0.6f, 1.f), 40.f, 36.f, GEngine ? GEngine->GetLargeFont() : nullptr, 1.f);
	DrawShadowedText(FString::Printf(TEXT("Enemies in arena: %d"), Enemies), FLinearColor(1.f, 0.6f, 0.6f, 1.f), 40.f, 66.f, GEngine ? GEngine->GetMediumFont() : nullptr, 1.f);

	if (Streak >= 3)
	{
		DrawShadowedText(FString::Printf(TEXT("KILLSTREAK x%d"), Streak), FLinearColor(1.f, 0.5f, 0.1f, 1.f), 40.f, 92.f, GEngine ? GEngine->GetMediumFont() : nullptr, 1.f);
	}
}

void AArenaHUD::DrawScoreboard(ASurvivalGameState* GS)
{
	if (!GS)
	{
		return;
	}

	TArray<ASurvivalPlayerState*> Players;
	for (APlayerState* Base : GS->PlayerArray)
	{
		if (ASurvivalPlayerState* PS = Cast<ASurvivalPlayerState>(Base))
		{
			Players.Add(PS);
		}
	}
	Players.Sort([](const ASurvivalPlayerState& A, const ASurvivalPlayerState& B) { return A.ArenaScore > B.ArenaScore; });

	const float X = Canvas->SizeX - 320.f;
	float Y = 36.f;

	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f), X - 10.f, Y - 6.f, 300.f, 28.f + Players.Num() * 24.f);
	DrawShadowedText(TEXT("PLAYERS"), FLinearColor::White, X, Y, GEngine ? GEngine->GetMediumFont() : nullptr, 1.f);
	Y += 28.f;

	for (ASurvivalPlayerState* PS : Players)
	{
		const FString Line = FString::Printf(TEXT("%s   %d  (%dK/%dD)"), *PS->GetPlayerName(), PS->ArenaScore, PS->Kills, PS->Deaths);
		DrawShadowedText(Line, FLinearColor(0.85f, 0.9f, 1.f, 1.f), X, Y, GEngine ? GEngine->GetMediumFont() : nullptr, 1.f);
		Y += 24.f;
	}
}

void AArenaHUD::DrawMatchOver(ASurvivalGameState* GS)
{
	if (!GS || !GS->bMatchOver)
	{
		return;
	}

	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), 0.f, 0.f, Canvas->SizeX, Canvas->SizeY);

	UFont* BigFont = GEngine ? GEngine->GetLargeFont() : nullptr;
	const FString Msg = FString::Printf(TEXT("%s  WINS!"), *GS->WinnerName);

	float TextW = 0.f;
	float TextH = 0.f;
	if (BigFont)
	{
		Canvas->TextSize(BigFont, Msg, TextW, TextH, 3.f, 3.f);
	}

	const float CX = Canvas->SizeX * 0.5f - TextW * 0.5f;
	const float CY = Canvas->SizeY * 0.4f;
	DrawShadowedText(Msg, FLinearColor(1.f, 0.85f, 0.2f, 1.f), CX, CY, BigFont, 3.f);

	const FString Sub = TEXT("MATCH OVER");
	float SubW = 0.f, SubH = 0.f;
	if (BigFont)
	{
		Canvas->TextSize(BigFont, Sub, SubW, SubH, 1.5f, 1.5f);
	}
	DrawShadowedText(Sub, FLinearColor::White, Canvas->SizeX * 0.5f - SubW * 0.5f, CY - 50.f, BigFont, 1.5f);
}
