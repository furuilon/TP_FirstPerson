// Arena Deathmatch - all gameplay UI drawn in C++ on the HUD canvas (no UMG assets required).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ArenaHUD.generated.h"

class ATP_FirstPersonCharacter;
class ASurvivalGameState;
class UFont;

UCLASS()
class TP_FIRSTPERSON_API AArenaHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	ATP_FirstPersonCharacter* GetOwningCharacter() const;
	ASurvivalGameState* GetArenaGameState() const;

	void DrawDamageVignette(ATP_FirstPersonCharacter* Char);
	void DrawCrosshair();
	void DrawHitMarker(ATP_FirstPersonCharacter* Char);
	void DrawHealthBar(ATP_FirstPersonCharacter* Char);
	void DrawScoreInfo(ASurvivalGameState* GS);
	void DrawScoreboard(ASurvivalGameState* GS);
	void DrawMatchOver(ASurvivalGameState* GS);

	void DrawShadowedText(const FString& Text, const FLinearColor& Color, float X, float Y, UFont* Font, float Scale = 1.f);
};
