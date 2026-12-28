// The HUD of the game (U2-U3): it puts the interface on screen (ULethesHudWidget in El comun, ULethesLifeWidget
// in Una vida), hands it the snapshot of each frame and does the selection of U2 (criterion 5):
// - left click on a person, a hut or work, or an animal (its house's herd) opens its sheet; the sheet is the
//   text's, read by the worker on the same day as soon as it is asked (UGalSimSubsystem::WatchSheets), and the log
//   says how long it took (<= 0.2 s);
// - double click on a person follows her with the camera (ALethesCameraPawn::FollowPerson);
// - right click on a person, the short menu (menus.md 4.2; no "mandar": an errand is asked from her sheet).
// The picking is done on screen: people and animals have no collision (ALethesPerson), so each one is a disc
// round its middle, projected with the camera; a hut, a disc of its diameter. People win over animals and
// animals over huts (they stand inside the huts' discs).
// The keys of the gestor's panels (menus.md 12): C castro, J assembly, N zones, R chronicle, Esc closes; in
// Una vida, Q the wheel, F follow the task (seguir), 1-6 the answers and choices of the band, E talk to whom she looks
// at and V from her eyes to over her shoulder (ALethesCameraPawn::Embody).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "InputCoreTypes.h"

#include "GalSimTypes.h"

#include "LethesHud.generated.h"

class ULethesCardWidget;
class ULethesHudWidget;
class ULethesLifeWidget;
class ULethesMapWidget;
class ULethesSitesWidget;
class ULethesZonesWidget;
class ALethesSites;
class ALethesZones;
class UGalSimSubsystem;
class ALethesCameraPawn;

UCLASS()
class LETHES_API ALethesHud : public AHUD
{
	GENERATED_BODY()

public:
	ALethesHud();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// Opens the sheet of a person, house, work or herd (and measures until it shows).
	void Select(EGalSimSheet Kind, int32 Id);

	// Takes the camera to it: a person, a house (its dwelling, or one of its people), a work, the croa (Id 0).
	void FocusOn(EGalSimSheet Kind, int32 Id);

	// Follows a person with the camera (0 lets her go).
	void Follow(int32 PersonId);

	// El comun (U4 criterion 1, Tab): down to a person, to live the day in her, and up again. LeadChosen takes the one of
	// the sheet, or the one followed, or the last one led.
	void Lead(int32 PersonId);
	void LeadChosen();
	void GoUp();

	// A warning clicked (menus.md 4.1): the camera goes to its place and, for the assembly's eve, its panel opens.
	void OnWarning(int32 Cause, int32 Who);

	// «Ir alli» of the Cronica (decision 0102): the camera to the site of a line (as galsim_world_site_label; -1 none),
	// else to who it is about (a person, or a house with bHouse), else to a house it touches; its sheet opens.
	void GoThere(int32 Who, bool bHouse, int32 Site, int32 House);

	// The person the camera follows (0 none): «mi casa» of the Cronica when nobody is led.
	int32 FollowedPerson() const;

	// Choosing the sites of the huts (colocar, U3b): the days a house opens its hut it opens by itself and the clock
	// waits; bLook takes the camera over the croa. A house of the card chosen; closing it goes on with the clock.
	void OpenSites(bool bLook);
	void ChooseSiteFor(int32 House);
	void CloseSites(bool bGoOn);
	bool HasSites() const;

	// ADR 0099: the decision card of that source (and subject) on the right, if the core has one; false: none (then
	// the old way). The panels of the gestor open the card where they used to compose a command that has one.
	bool OpenCard(EGalSimCardSource Source, int32 Subject = 0);

	// The zones on the ground while the panel of zones is open: the camera up to see them all, and the site chosen.
	void LookAtZones();
	void ChooseZone(int32 Site) { ZoneSite = Site; }

	UGalSimSubsystem* GetSim() const;

	// Two clicks closer than this (s, px) are a double click.
	UPROPERTY(EditAnywhere, Category = "Lethes|Seleccion")
	float DoubleClickSeconds = 0.35f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Seleccion")
	float DoubleClickPixels = 8.0f;

	// The smallest disc a person or an animal gets on screen, in pixels (far away they are a few pixels tall).
	UPROPERTY(EditAnywhere, Category = "Lethes|Seleccion")
	float MinPickPixels = 12.0f;

private:
	bool PickAt(const FVector2D& Mouse, EGalSimSheet& OutKind, int32& OutId) const;
	// What lies on the ground under the cursor and is of nobody: a woodpile (the larder), the stone (the works) or the trail
	// of a theft (what is known of it). The panel and the tab that tell of it, or false. Hut: the one the cursor is on (its
	// work; 0 none), that hides what is behind it.
	bool PickThing(const FVector2D& Mouse, int32 Hut, FName& OutPanel, FName& OutTab) const;
	void HandleMouse(double Now);
	void HandleKeys();
	void ToggleMap(); // M in Una vida, or "Ir a..." of the wheel
	void TickSites(const FGalSimSnapshotPtr& Snapshot);
	int32 SiteAt(const FVector2D& Mouse) const;
	int32 ActiveSiteHouse() const { return SiteHouse != 0 ? SiteHouse : CardSiteHouse; }
	void LookOverSites(bool bCardOnRight = false);
	void TickZones(const FGalSimSnapshotPtr& Snapshot);
	int32 ZoneAt(const FVector2D& Mouse) const;
	void GiveSite(int32 Site);
	// The tour of the interface for the tests of the PC (-LethesRecorrido=castro+zonas+persona:18+clic:18+rueda;
	// tools/unreal/primera.ps1 -Recorrido): a step every few seconds, each with its screenshot ui_<n>_<step>.png.
	void Tour(double Now);
	void Film();
	void Say(const FString& Words);
	ALethesCameraPawn* CameraPawn() const;
	bool WhereIs(EGalSimSheet Kind, int32 Id, FVector& OutLocation) const;

	UPROPERTY()
	TObjectPtr<ULethesHudWidget> Gestor;

	UPROPERTY()
	TObjectPtr<ULethesLifeWidget> Life;

	// ADR 0099: the decision cards and «Lo que toca» (El comun).
	UPROPERTY()
	TObjectPtr<ULethesCardWidget> Cards;

	UPROPERTY()
	TObjectPtr<ULethesMapWidget> Map;

	UPROPERTY()
	TObjectPtr<ULethesSitesWidget> SitesPanel;

	UPROPERTY()
	TObjectPtr<ALethesSites> SitesOnGround;

	UPROPERTY()
	TObjectPtr<ULethesZonesWidget> ZonesWords;

	UPROPERTY()
	TObjectPtr<ALethesZones> ZonesOnGround;

	bool bZonesShown = false;
	int32 ZoneSite = -1;         // the site chosen on the ground, by code

	int32 SiteHouse = 0;         // the house whose site is being chosen; 0 the screen is closed
	int32 CardSiteHouse = 0;     // ADR 0099: the house of the open card of a hut: its stakes lit, a click gives one
	int32 CardSitesLooked = -1;  // the day the camera went up over the stakes of a card (once a day)
	int32 HoverSite = 0;
	int32 TourSite = 0;          // the site under the cursor in a tour
	int32 SitesOpenedDay = -1;   // the day it opened by itself: once a day
	bool bSitesPaused = false;   // the clock waits for the choice
	FGalSimSnapshotPtr SitesShown;

	double LastClickAt = -10.0;
	FVector2D LastClickAtPixel = FVector2D::ZeroVector;
	int32 LastClickPerson = 0;
	bool bWasLife = false;
	bool bWasHeld = false; // by a card that stops the time
	bool bMapOpen = false;
	int32 MapView = -1; // the view it was opened in: another one closes it
	int32 LastLed = 0;
	FKey TourKey = EKeys::Invalid; // held by the tour ("tecla:W:2")
	double TourKeyUntil = 0.0;
	bool bInfoDecided = false;
	TArray<FString> TourSteps;
	int32 TourStep = -1; // the step shown; -1 before the first
	double TourNextAt = -1.0;
	bool bTourShot = true;
	bool bTourWaits = false;
	int32 FilmFrame = -1; // the next one to write; 0 no film, -1 not read yet
	TSharedPtr<class SWidget> NoteWidget;
	TArray<FGalSimSheetKey> Watching;
};
