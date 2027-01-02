// The HUD of the game (U2-U3). See LethesHud.h.
#include "LethesHud.h"

#include "Blueprint/UserWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

#include "GalSimSubsystem.h"
#include "GalSimTestActor.h"
#include "LethesAnimal.h"
#include "LethesCameraPawn.h"
#include "LethesGestures.h"
#include "LethesGround.h"
#include "LethesHeaps.h"
#include "LethesHudWidget.h"
#include "LethesHut.h"
#include "LethesLifeWidget.h"
#include "LethesMapWidget.h"
#include "LethesPerson.h"
#include "LethesPlaces.h"
#include "LethesScene.h"
#include "LethesSites.h"
#include "LethesSitesWidget.h"
#include "LethesCardWidget.h"
#include "LethesSky.h"
#include "LethesTracks.h"
#include "LethesUi.h"
#include "LethesMountain.h"
#include "LethesZones.h"
#include "LethesZonesWidget.h"

ALethesHud::ALethesHud()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ALethesHud::BeginPlay()
{
	Super::BeginPlay();
	APlayerController* Player = GetOwningPlayerController();
	if (Player == nullptr)
	{
		return;
	}
	// PC: comprobar firma (CreateWidget<T>(APlayerController*, TSubclassOf<UUserWidget>) with a native class).
	Gestor = CreateWidget<ULethesHudWidget>(Player, ULethesHudWidget::StaticClass());
	Life = CreateWidget<ULethesLifeWidget>(Player, ULethesLifeWidget::StaticClass());
	if (Gestor != nullptr)
	{
		Gestor->SetHud(this);
		Gestor->AddToViewport(10);
	}
	Cards = CreateWidget<ULethesCardWidget>(Player, ULethesCardWidget::StaticClass());
	if (Cards != nullptr)
	{
		Cards->SetHud(this);
		Cards->AddToViewport(12); // over the gestor and the words over the stakes
		Cards->SetVisibility(ESlateVisibility::Collapsed);
	}
	SitesPanel = CreateWidget<ULethesSitesWidget>(Player, ULethesSitesWidget::StaticClass());
	if (SitesPanel != nullptr)
	{
		SitesPanel->SetHud(this);
		SitesPanel->AddToViewport(11);
		SitesPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
	SitesOnGround = GetWorld()->SpawnActor<ALethesSites>();
	ZonesWords = CreateWidget<ULethesZonesWidget>(Player, ULethesZonesWidget::StaticClass());
	if (ZonesWords != nullptr)
	{
		ZonesWords->Send = [this](const FString& Command) { Gestor->RunCommand(Command); };
		ZonesWords->Asks = [this]() { ZoneSite = -1; };
		ZonesWords->AddToViewport(9); // under the panels
		ZonesWords->SetVisibility(ESlateVisibility::Collapsed);
	}
	ZonesOnGround = GetWorld()->SpawnActor<ALethesZones>();
	if (Life != nullptr)
	{
		Life->SetHud(this);
		Life->AddToViewport(10);
		Life->SetVisibility(ESlateVisibility::Collapsed);
		Life->OpenMap = [this]() { ToggleMap(); };
	}
	Map = CreateWidget<ULethesMapWidget>(Player, ULethesMapWidget::StaticClass());
	if (Map != nullptr)
	{
		Map->AddToViewport(12);
		Map->SetVisibility(ESlateVisibility::Collapsed);
		Map->Close = [this]() { ToggleMap(); };
		Map->Go = [this](FName Place, FName Site)
		{
			if (TActorIterator<ALethesScene> Scene(GetWorld()); Scene)
			{
				Scene->SendLed(Place, Site);
			}
			GetSim()->SendCommand(TEXT("ir ") + Place.ToString());
			ToggleMap();
		};
	}
	UE_LOG(LogTemp, Log, TEXT("Lethes: interfaz en C++ (gestor %s, una vida %s; game/Datos/interfaz.json)"),
		Gestor != nullptr ? TEXT("si") : TEXT("NO"), Life != nullptr ? TEXT("si") : TEXT("NO"));
}

UGalSimSubsystem* ALethesHud::GetSim() const
{
	const UGameInstance* Game = GetGameInstance();
	return Game != nullptr ? Game->GetSubsystem<UGalSimSubsystem>() : nullptr;
}

ALethesCameraPawn* ALethesHud::CameraPawn() const
{
	const APlayerController* Player = GetOwningPlayerController();
	return Player != nullptr ? Cast<ALethesCameraPawn>(Player->GetPawn()) : nullptr;
}

void ALethesHud::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UGalSimSubsystem* Sim = GetSim();
	if (Sim == nullptr || Gestor == nullptr || Life == nullptr || Cards == nullptr)
	{
		return;
	}
	// The debug lines of the first scene would sit under the bar: off, unless -LethesInfo (docs/tareas-pc.md 3.27).
	if (!bInfoDecided && GetWorld() != nullptr)
	{
		const bool bInfo = FParse::Param(FCommandLine::Get(), TEXT("LethesInfo"));
		for (TActorIterator<AGalSimTestActor> It(GetWorld()); It; ++It)
		{
			It->bShowOnScreenInfo = bInfo;
			bInfoDecided = true;
		}
	}
	const double Now = FApp::GetCurrentTime(); // of the frame: with -benchmark (a film) it is the film's
	const bool bLife = Sim->IsLife();
	if (bLife != bWasLife || Watching.Num() == 0)
	{
		if (bLife && !bWasLife)
		{
			CloseSites(false);
			Gestor->HideMenu();
			Gestor->CloseSheet();
			Gestor->ClosePanels();
			ZoneSite = -1;
			TickZones(Sim->GetSnapshot()); // the zones off the ground
		}
		if (!bLife && bMapOpen)
		{
			ToggleMap();
		}
		bWasLife = bLife;
		Gestor->SetVisibility(bLife ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
		Cards->SetVisibility(bLife ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
		Life->SetVisibility(bLife ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	const FGalSimSnapshotPtr Snapshot = Sim->GetSnapshot();
	if (bLife)
	{
		Life->Refresh(*Sim, Snapshot, Now);
		// She is lived from her own eyes (U4a); without anybody (choosing, or her life ended), from above.
		ALethesCameraPawn* Pawn = CameraPawn();
		if (Pawn != nullptr && Snapshot.IsValid())
		{
			Pawn->Embody(Snapshot->Life.bChoosing ? 0 : Snapshot->Life.Person);
			if (bMapOpen && (Pawn->GetEmbodiedId() == 0 || Snapshot->Life.ViewNumber != MapView))
			{
				ToggleMap();
			}
			FVector Where;
			if (bMapOpen && WhereIs(EGalSimSheet::Person, Pawn->GetEmbodiedId(), Where))
			{
				Map->MoveHer(Where, Pawn->GetActorRotation().Yaw);
			}
			Pawn->SetCursorFree(bMapOpen || Life->IsWheelOpen() || Life->IsStopOpen() || Life->IsTheftsOpen() || Life->IsYouOpen() || Life->IsTyping());
			const FString* Name = Snapshot->Life.LookedAt.Find(Pawn->GetLookedAtId());
			Life->ShowLookedAt(Pawn->GetEmbodiedId() != 0 && !Life->IsWheelOpen(), Name != nullptr ? *Name : FString());
			LastLed = Pawn->GetEmbodiedId() != 0 ? Pawn->GetEmbodiedId() : LastLed;
		}
	}
	else
	{
		if (ALethesCameraPawn* Pawn = CameraPawn(); Pawn != nullptr && Pawn->GetEmbodiedId() != 0)
		{
			Pawn->Embody(0); // up again, over where she was
			Life->Leave();
		}
		if (Sim->IsHeld() != bWasHeld)
		{
			bWasHeld = Sim->IsHeld();
			if (bWasHeld)
			{
				ZoneSite = -1; // what stops the time is seen: no sheet in its place
				Gestor->CloseSheet();
			}
		}
		Gestor->Refresh(*Sim, Snapshot, Now);
		// The cards wait while the old screen of the sites is open (U3b, without cards from the core).
		Cards->SetVisibility(SiteHouse == 0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		Cards->Refresh(*Sim, Snapshot, Now, !Gestor->OpenPanel().IsNone(), Gestor->HasSheet() || ZoneSite >= 0);
		TickSites(Snapshot);
		TickZones(Snapshot);
	}
	// What the worker reads each day for the interface (the open sheet and panel, the assembly).
	TArray<FGalSimSheetKey> Keys = bLife ? TArray<FGalSimSheetKey>() : Gestor->WatchedSheets();
	if (bLife && Life->IsYouOpen())
	{
		FGalSimSheetKey You;
		You.Kind = Life->YouSheet();
		Keys.Add(You);
	}
	if (bLife && Life->IsTheftsOpen())
	{
		FGalSimSheetKey Thefts;
		Thefts.Kind = EGalSimSheet::Thefts;
		Keys.Add(Thefts);
	}
	if (ActiveSiteHouse() != 0)
	{
		FGalSimSheetKey Card;
		Card.Kind = EGalSimSheet::Sites;
		Keys.Add(Card);
	}
	if (Keys.Num() == 0)
	{
		FGalSimSheetKey None;
		None.Kind = EGalSimSheet::Person;
		None.Id = 0; // nothing to read (galsim_game_sheet gives 0): only so that Watching is never empty
		Keys.Add(None);
	}
	if (!(Keys == Watching))
	{
		Watching = Keys;
		Sim->WatchSheets(Keys);
	}
	HandleMouse(Now);
	HandleKeys();
	Tour(Now);
	Film();
}

void ALethesHud::ToggleMap()
{
	UGalSimSubsystem* Sim = GetSim();
	const FGalSimSnapshotPtr Snapshot = Sim != nullptr ? Sim->GetSnapshot() : FGalSimSnapshotPtr();
	const ALethesCameraPawn* Pawn = CameraPawn();
	if (Map == nullptr || (!bMapOpen && (!Snapshot.IsValid() || !Sim->IsLife() || Pawn == nullptr || Pawn->GetEmbodiedId() == 0)))
	{
		return;
	}
	bMapOpen = !bMapOpen;
	Map->SetVisibility(bMapOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	Life->SetVisibility(bMapOpen ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	if (bMapOpen)
	{
		if (Life->IsWheelOpen())
		{
			Life->ToggleWheel();
		}
		MapView = Snapshot->Life.ViewNumber;
		const FGalSimPerson* Her = Snapshot->People.FindByPredicate([&Snapshot](const FGalSimPerson& One) { return One.Id == Snapshot->Life.Person; });
		Map->Open(Snapshot, FLethesPlaces::Get(Sim->GetDataDirectory()), Her != nullptr ? Her->Name : FString());
	}
}

bool ALethesHud::HasSites() const
{
	const UGalSimSubsystem* Sim = GetSim();
	const FGalSimSnapshotPtr Snapshot = Sim != nullptr ? Sim->GetSnapshot() : FGalSimSnapshotPtr();
	return Snapshot.IsValid() && Snapshot->Sites.Houses.Num() > 0;
}

void ALethesHud::OpenSites(bool bLook)
{
	UGalSimSubsystem* Sim = GetSim();
	if (!HasSites() || Sim->IsLife() || SitesPanel == nullptr || SitesOnGround == nullptr)
	{
		return;
	}
	if (SiteHouse == 0)
	{
		Gestor->HideMenu();
		Gestor->CloseSheet();
		Gestor->ClosePanels();
		SiteHouse = Sim->GetSnapshot()->Sites.Houses[0];
		SitesShown.Reset();
		SitesPanel->ShowWordsOnly(false);
		SitesPanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		if (Sim->GetSpeedMode() != EGalSimSpeed::Paused)
		{
			Sim->SetSpeedMode(EGalSimSpeed::Paused);
			bSitesPaused = true;
		}
	}
	if (bLook)
	{
		LookOverSites();
	}
}

void ALethesHud::LookOverSites(bool bCardOnRight)
{
	if (ALethesCameraPawn* Pawn = CameraPawn())
	{
		// From above and near enough to read the stakes: the first enclosure is some 50 m across. The panel of
		// the sites covers the left of the screen and a decision card the right: the camera looks a little to that side of
		// the middle of the croa (for the card also further on, where the best sites are), so the stakes stay in the clear.
		Pawn->FollowPerson(0);
		const FVector Ahead = Pawn->GetActorRotation().Vector().GetSafeNormal2D();
		const FVector Right = Ahead.RotateAngleAxis(90.0, FVector::UpVector);
		Pawn->LookFrom(Pawn->LookAtOnStart + (bCardOnRight ? Right * 1300.0 + Ahead * 700.0 : Right * -900.0), 3000.0, -45.0);
	}
}

bool ALethesHud::OpenCard(EGalSimCardSource Source, int32 Subject)
{
	const UGalSimSubsystem* Sim = GetSim();
	if (Cards == nullptr || Sim == nullptr || Sim->IsLife() || !Cards->OpenSource(Source, Subject))
	{
		return false;
	}
	if (Gestor != nullptr)
	{
		Gestor->HideMenu();
		Gestor->ClosePanels(); // the card is on the right and «Lo que toca» on the left: the panel would cover it
	}
	return true;
}

void ALethesHud::ChooseSiteFor(int32 House)
{
	SiteHouse = House;
	SitesShown.Reset();
	OpenSites(true);
}

void ALethesHud::CloseSites(bool bGoOn)
{
	if (SiteHouse == 0)
	{
		return;
	}
	SiteHouse = 0;
	HoverSite = 0;
	TourSite = 0;
	SitesPanel->SetVisibility(ESlateVisibility::Collapsed);
	if (const FGalSimSnapshotPtr Snapshot = GetSim()->GetSnapshot())
	{
		SitesOnGround->ShowHouse(*Snapshot, 0, FLethesPlaces::Get(GetSim()->GetDataDirectory()));
	}
	if (bGoOn && bSitesPaused && GetSim()->GetSpeedMode() == EGalSimSpeed::Paused)
	{
		GetSim()->TogglePause();
	}
	bSitesPaused = false;
}

int32 ALethesHud::SiteAt(const FVector2D& Mouse) const
{
	const APlayerController* Player = GetOwningPlayerController();
	const UGalSimSubsystem* Sim = GetSim();
	const FGalSimSnapshotPtr Snapshot = Sim != nullptr ? Sim->GetSnapshot() : FGalSimSnapshotPtr();
	if (Player == nullptr || Player->PlayerCameraManager == nullptr || !Snapshot.IsValid() || SitesOnGround == nullptr)
	{
		return 0;
	}
	const FVector Right = FRotationMatrix(Player->PlayerCameraManager->GetCameraRotation()).GetScaledAxis(EAxis::Y);
	int32 Found = 0;
	double Best = 1.0;
	for (const FGalSimSitePlot& Plot : Snapshot->Sites.Plots)
	{
		FVector Top;
		FVector2D Centre;
		FVector2D Edge;
		if (Plot.House != ActiveSiteHouse() || !SitesOnGround->TopOf(Plot.Site, Top) || !Player->ProjectWorldLocationToScreen(Top, Centre) ||
			!Player->ProjectWorldLocationToScreen(Top + Right * SitesOnGround->GetRadiusCm(), Edge))
		{
			continue;
		}
		const double Share = (Mouse - Centre).Size() / FMath::Max((Edge - Centre).Size(), 14.0);
		if (Share < Best)
		{
			Best = Share;
			Found = Plot.Site;
		}
	}
	return Found;
}

void ALethesHud::GiveSite(int32 Site)
{
	const FGalSimSnapshotPtr Snapshot = GetSim()->GetSnapshot();
	if (Site == 0 || SiteHouse == 0 || !Snapshot.IsValid())
	{
		return;
	}
	// The text checks it and answers (also why not); then the next house of the card with no site yet.
	GetSim()->SendCommand(FString::Printf(TEXT("sitio %d %d"), SiteHouse, Site));
	const TArray<int32>& Houses = Snapshot->Sites.Houses;
	TSet<int32> Given = {SiteHouse};
	for (const FGalSimSitePlot& Plot : Snapshot->Sites.Plots)
	{
		if (Plot.ChosenBy != 0 && Plot.Site != Site)
		{
			Given.Add(Plot.ChosenBy);
		}
	}
	const int32 From = Houses.IndexOfByKey(SiteHouse);
	for (int32 Step = 1; Step < Houses.Num(); ++Step)
	{
		const int32 Next = Houses[(From + Step) % Houses.Num()];
		if (!Given.Contains(Next))
		{
			SiteHouse = Next;
			SitesShown.Reset();
			return;
		}
	}
}

void ALethesHud::TickSites(const FGalSimSnapshotPtr& Snapshot)
{
	if (!Snapshot.IsValid() || SitesPanel == nullptr || SitesOnGround == nullptr)
	{
		return;
	}
	const bool bAny = Snapshot->Sites.Houses.Num() > 0;
	// ADR 0099: with the cards of the core the card of the huts is the stop (it holds the clock itself); the old screen
	// only opens by itself without them.
	const bool bCardsOfSites = Snapshot->Cards.Cards.ContainsByPredicate([](const FGalSimCard& One)
	{
		return One.Source == EGalSimCardSource::Sites || One.Source == EGalSimCardSource::SiteHouse || One.Source == EGalSimCardSource::SiteMove;
	});
	if (bCardsOfSites)
	{
		SitesOpenedDay = Snapshot->Date.DaysElapsed; // decided with the cards: the old screen does not open after the last one
	}
	if (SiteHouse == 0)
	{
		// The open card is the hut of one house: its stakes on the ground, the cursor over them, a click gives one.
		const int32 Wanted = Cards != nullptr && Snapshot->Sites.Houses.Contains(Cards->SiteHouse()) ? Cards->SiteHouse() : 0;
		if (Wanted != CardSiteHouse)
		{
			CardSiteHouse = Wanted;
			SitesPanel->ShowWordsOnly(Wanted != 0);
			SitesPanel->SetVisibility(Wanted != 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
			SitesShown.Reset();
			if (Wanted == 0)
			{
				HoverSite = 0;
				SitesOnGround->ShowHouse(*Snapshot, 0, FLethesPlaces::Get(GetSim()->GetDataDirectory()));
			}
			else if (CardSitesLooked != Snapshot->Date.DaysElapsed && !FParse::Param(FCommandLine::Get(), TEXT("LethesSinParar")))
			{
				CardSitesLooked = Snapshot->Date.DaysElapsed;
				LookOverSites(true);
			}
		}
		if (CardSiteHouse != 0)
		{
			if (Snapshot != SitesShown)
			{
				SitesShown = Snapshot;
				SitesOnGround->ShowHouse(*Snapshot, CardSiteHouse, FLethesPlaces::Get(GetSim()->GetDataDirectory()));
			}
			float MouseX = 0.0f;
			float MouseY = 0.0f;
			const APlayerController* Player = GetOwningPlayerController();
			HoverSite = TourSite != 0 ? TourSite : Player != nullptr && !Cards->IsOver() && Player->GetMousePosition(MouseX, MouseY) ? SiteAt(FVector2D(MouseX, MouseY)) : 0;
			SitesOnGround->SetHover(HoverSite);
			SitesPanel->Refresh(Snapshot, CardSiteHouse, HoverSite, *SitesOnGround);
			return;
		}
	}
	if (bAny && !bCardsOfSites && SitesOpenedDay != Snapshot->Date.DaysElapsed)
	{
		// Once a day, by itself (P1480: it stops the time once); not in the measures (primera.ps1), which run alone.
		SitesOpenedDay = Snapshot->Date.DaysElapsed;
		if (!FParse::Param(FCommandLine::Get(), TEXT("LethesSinParar")))
		{
			OpenSites(false);
		}
	}
	if (SiteHouse == 0)
	{
		return;
	}
	if (!Snapshot->Sites.Houses.Contains(SiteHouse))
	{
		CloseSites(false); // the day went by: each house has gone where it could
		return;
	}
	if (Snapshot != SitesShown)
	{
		SitesShown = Snapshot;
		SitesOnGround->ShowHouse(*Snapshot, SiteHouse, FLethesPlaces::Get(GetSim()->GetDataDirectory()));
	}
	float X = 0.0f;
	float Y = 0.0f;
	const APlayerController* Player = GetOwningPlayerController();
	HoverSite = TourSite != 0 ? TourSite : Player != nullptr && Player->GetMousePosition(X, Y) ? SiteAt(FVector2D(X, Y)) : 0;
	SitesOnGround->SetHover(HoverSite);
	SitesPanel->Refresh(Snapshot, SiteHouse, HoverSite, *SitesOnGround);
}

int32 ALethesHud::ZoneAt(const FVector2D& Mouse) const
{
	const APlayerController* Player = GetOwningPlayerController();
	FVector From;
	FVector Way;
	FVector Ground;
	if (Player == nullptr || ZonesOnGround == nullptr || !Player->DeprojectScreenPositionToWorld(Mouse.X, Mouse.Y, From, Way) ||
		!LethesGround::Trace(GetWorld(), From, From + Way * 400000.0, Ground, this))
	{
		return -1;
	}
	return ZonesOnGround->SiteAt(FVector2D(Ground.X, Ground.Y));
}

void ALethesHud::TickZones(const FGalSimSnapshotPtr& Snapshot)
{
	if (!Snapshot.IsValid() || ZonesOnGround == nullptr || ZonesWords == nullptr)
	{
		return;
	}
	ZonesOnGround->Prepare(*Snapshot, FLethesPlaces::Get(GetSim()->GetDataDirectory())); // what site a click is on
	const bool bShow = SiteHouse == 0 && (Gestor->OpenPanel() == FName(TEXT("zonas")) || ZoneSite >= 0);
	if (bShow != bZonesShown)
	{
		bZonesShown = bShow;
		ZonesWords->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		if (!bShow)
		{
			ZoneSite = -1;
			ZonesOnGround->Hide();
		}
	}
	if (!bShow)
	{
		return;
	}
	ZonesOnGround->Show(*Snapshot, FLethesPlaces::Get(GetSim()->GetDataDirectory()));
	float X = 0.0f;
	float Y = 0.0f;
	const APlayerController* Player = GetOwningPlayerController();
	const bool bOnGround = !Gestor->IsOverPanel() && !ZonesWords->IsOver() && Player != nullptr && Player->GetMousePosition(X, Y);
	const int32 Over = bOnGround ? ZoneAt(FVector2D(X, Y)) : -1;
	ZonesOnGround->SetOver(Over >= 0 ? Over : ZoneSite);
	// A sheet of a person or a hut has the same place on screen: it wins.
	ZonesWords->Refresh(Snapshot, Gestor->HasSheet() ? -1 : ZoneSite >= 0 ? ZoneSite : Over, ZoneSite >= 0);
}

void ALethesHud::LookAtZones()
{
	if (ALethesCameraPawn* Pawn = CameraPawn())
	{
		// The fields lie to the west and the south of the croa, some 900 m across; the panel covers the left of the
		// screen, so the camera looks to the left of the middle of them.
		Pawn->FollowPerson(0);
		const FVector Aside = Pawn->GetActorRotation().Vector().GetSafeNormal2D().RotateAngleAxis(-90.0, FVector::UpVector);
		Pawn->LookFrom(Pawn->LookAtOnStart + FVector(-32000.0, 3000.0, 0.0) + Aside * 18000.0, 40000.0, -58.0);
	}
}

void ALethesHud::Film()
{
	// -LethesVideo: every frame to Saved/Video with the interface on it (primera.ps1 -Video, with a fixed step of time).
	if (FilmFrame < 0)
	{
		FilmFrame = FParse::Param(FCommandLine::Get(), TEXT("LethesVideo")) ? 1 : 0;
	}
	if (FilmFrame > 0 && TourStep >= 0)
	{
		const FString Name = FString::Printf(TEXT("f_%05d.png"), FilmFrame++);
		FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Video"), Name), true, false);
	}
}

void ALethesHud::Say(const FString& Words)
{
	UGameViewportClient* Screen = GetWorld()->GetGameViewport();
	if (Screen == nullptr)
	{
		return;
	}
	if (NoteWidget.IsValid())
	{
		Screen->RemoveViewportWidgetContent(NoteWidget.ToSharedRef());
		NoteWidget.Reset();
	}
	if (!Words.IsEmpty())
	{
		NoteWidget = SNew(SBox)
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Bottom)
			.Padding(FMargin(0.0f, 0.0f, 24.0f, 80.0f))
			.Visibility(EVisibility::HitTestInvisible)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox"))
				.BorderBackgroundColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f))
				.Padding(FMargin(18.0f, 8.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(Words))
					.Font(LethesUi::Font(LethesUi::EFont::BodyMedium, 18.0f))
					.ColorAndOpacity(FLinearColor::White)
					.WrapTextAt(440.0f)
				]
			];
		Screen->AddViewportWidgetContent(NoteWidget.ToSharedRef(), 100);
	}
}

void ALethesHud::Tour(double Now)
{
	constexpr double FirstSeconds = 15.0;
	constexpr double StepSeconds = 4.0;
	constexpr double ShotSeconds = 1.5; // before the next step
	if (TourKey.IsValid() && Now >= TourKeyUntil)
	{
		GetOwningPlayerController()->InputKey(FInputKeyEventArgs::CreateSimulated(TourKey, IE_Released, 0.0f));
		TourKey = EKeys::Invalid;
		if (const AActor* Her = CameraPawn())
		{
			UE_LOG(LogTemp, Display, TEXT("Lethes: tras la tecla, la vista en %s, %s"), *Her->GetActorLocation().ToCompactString(), *Her->GetActorRotation().ToCompactString());
		}
	}
	if (TourNextAt < 0.0)
	{
		FString Line;
		FParse::Value(FCommandLine::Get(), TEXT("LethesRecorrido="), Line);
		if (Line.StartsWith(TEXT("@")))
		{
			FFileHelper::LoadFileToStringArray(TourSteps, *Line.Mid(1)); // a step a line, in UTF-8
			TourSteps.RemoveAll([](const FString& Step) { return Step.TrimStartAndEnd().IsEmpty() || Step.StartsWith(TEXT("#")); });
			TourSteps.Insert(TEXT("inicio"), 0);
		}
		else
		{
			Line.ParseIntoArray(TourSteps, TEXT("+"));
		}
		TourNextAt = Now + FirstSeconds;
	}
	if (TourSteps.Num() == 0)
	{
		return;
	}
	if (!bTourShot && FilmFrame <= 0 && Now >= TourNextAt - ShotSeconds)
	{
		bTourShot = true;
		const FString Name = FString::Printf(TEXT("ui_%02d_%s.png"), TourStep + 1, *TourSteps[TourStep].Replace(TEXT(":"), TEXT("_")));
		FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Capturas"), Name), true, false);
	}
	if (Now < TourNextAt || TourStep + 1 >= TourSteps.Num())
	{
		return;
	}
	if (bTourWaits && GetSim()->GetSpeedMode() == EGalSimSpeed::UntilWarning)
	{
		return; // espera:aviso
	}
	bTourWaits = false;
	++TourStep;
	TourNextAt = Now + StepSeconds;
	bTourShot = false;
	FString Step = TourSteps[TourStep];
	FString Rest;
	int32 Id = 0;
	if (Step.Split(TEXT(":"), &Step, &Rest))
	{
		Id = FCString::Atoi(*Rest);
	}
	UE_LOG(LogTemp, Display, TEXT("Lethes: recorrido %d, %s"), TourStep + 1, *TourSteps[TourStep]);
	if (Step == TEXT("espera"))
	{
		// espera:12, twelve seconds more; espera:aviso, until «hasta el proximo aviso» stops.
		bTourWaits = Rest == TEXT("aviso");
		TourNextAt = Now + (bTourWaits ? 1.0 : FMath::Max(FCString::Atod(*Rest), 0.1));
		return;
	}
	if (Step == TEXT("nota"))
	{
		Say(Rest); // nota:words, a caption for a film; nota: takes it away
		TourNextAt = Now + 0.1;
		return;
	}
	if (Step == TEXT("velocidad"))
	{
		// velocidad:0 pause, 1-3, 4 until the next warning
		GetSim()->SetSpeedMode(static_cast<EGalSimSpeed>(static_cast<int32>(EGalSimSpeed::Paused) + FMath::Clamp(Id, 0, 4)));
		TourNextAt = Now + 0.1;
		return;
	}
	if (Step == TEXT("salir"))
	{
		FPlatformMisc::RequestExit(false);
		return;
	}
	const UGalSimSubsystem* Sim = GetSim();
	const FGalSimSnapshotPtr Snapshot = Sim->GetSnapshot();
	if (Step == TEXT("tiempo"))
	{
		// tiempo:0 dry, tiempo:1 orballo, tiempo:2 rain, until tiempo:-1.
		if (TActorIterator<ALethesScene> Scene(GetWorld()); Scene && Scene->GetSky() != nullptr)
		{
			Scene->GetSky()->SetTestRain(Id);
		}
		return;
	}
	if (Step == TEXT("dia"))
	{
		// dia:300, the trees as on that day of the year, until dia:0.
		if (TActorIterator<ALethesScene> Scene(GetWorld()); Scene && Scene->GetSky() != nullptr)
		{
			Scene->GetSky()->SetTestDay(Id);
		}
		return;
	}
	if (Step == TEXT("monte"))
	{
		// monte:arde:0.4, the patches of the valley burning, that far; monte:negro:12, burnt twelve days ago; monte:dejado:1500,
		// so many days without work; monte:real, the core's again; monte:mirar:25, the camera on the fire from 25 m.
		FString How = Rest;
		FString Number;
		Rest.Split(TEXT(":"), &How, &Number);
		if (TActorIterator<ALethesScene> Scene(GetWorld()); Scene && Scene->GetMountain() != nullptr)
		{
			FVector Fire;
			if (How == TEXT("mirar"))
			{
				if (CameraPawn() != nullptr && Scene->GetMountain()->GetFire(Fire))
				{
					CameraPawn()->FollowPerson(0);
					CameraPawn()->LookFrom(Fire, FMath::Max(FCString::Atod(*Number), 3.0) * 100.0, -14.0);
				}
				return;
			}
			const bool bFire = How == TEXT("arde");
			Scene->GetMountain()->Test(bFire || How == TEXT("negro") ? 1 : How == TEXT("dejado") ? 2 : 0, bFire ? 0 : FCString::Atoi(*Number), FCString::Atod(*Number));
		}
		return;
	}
	if (Step == TEXT("cerca"))
	{
		// cerca, to the log: who is within six metres of the camera and what each one plays.
		const APlayerCameraManager* Eyes = GetOwningPlayerController() != nullptr ? GetOwningPlayerController()->PlayerCameraManager.Get() : nullptr;
		for (TActorIterator<ALethesPerson> It(GetWorld()); It && Eyes != nullptr; ++It)
		{
			const double Away = FVector::Dist2D(It->GetActorLocation(), Eyes->GetCameraLocation());
			if (Away < 600.0)
			{
				UE_LOG(LogTemp, Display, TEXT("Lethes: recorrido, cerca %d a %.0f cm%s: %s"), It->GetPersonId(), Away, It->IsLed() ? TEXT(" (llevada)") : TEXT(""), *It->GetPlayingName());
			}
		}
		return;
	}
	if (Step == TEXT("tecla") && !Sim->IsLife())
	{
		TourKey = FKey(*Rest); // over the castro: a press (tecla:Tab)
		TourKeyUntil = Now + 0.05;
		GetOwningPlayerController()->InputKey(FInputKeyEventArgs::CreateSimulated(TourKey, IE_Pressed, 1.0f));
		return;
	}
	if (Sim->IsLife())
	{
		// tecla:W:2, that key held two seconds; raton:300:-40, the mouse moved (degrees to the right and up), as real input.
		FString First;
		FString Second;
		if (!Rest.Split(TEXT(":"), &First, &Second))
		{
			First = Rest;
		}
		if (Step == TEXT("tecla"))
		{
			TourKey = FKey(*First);
			TourKeyUntil = Now + FMath::Max(FCString::Atod(*Second), 0.05);
			GetOwningPlayerController()->InputKey(FInputKeyEventArgs::CreateSimulated(TourKey, IE_Pressed, 1.0f));
		}
		else if (Step == TEXT("raton") && CameraPawn() != nullptr)
		{
			const float PerDegree = 1.0f / (CameraPawn()->LookDegPerUnit * 0.07f); // BaseInput.ini: 0.07 a count
			GetOwningPlayerController()->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX, IE_Axis, FCString::Atof(*First) * PerDegree, 1));
			GetOwningPlayerController()->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY, IE_Axis, FCString::Atof(*Second) * PerDegree, 1));
		}
		else if (Step == TEXT("rueda"))
		{
			Life->ToggleWheel();
		}
		else if (Step == TEXT("robo"))
		{
			Life->SayStop(Rest.Replace(TEXT("_"), TEXT(" "))); // robo:perseguir_ya, a button of the card of a theft
		}
		else if (Step == TEXT("mapa") && Map != nullptr)
		{
			// mapa opens or closes it; mapa:castro, that view; mapa:vado, that place chosen; mapa:vado:ir, "Ir alli".
			if (First.IsEmpty())
			{
				ToggleMap();
			}
			else if (First == TEXT("castro") || First == TEXT("alrededores"))
			{
				Map->ShowView(FName(*First));
			}
			else if (Second == TEXT("ir"))
			{
				const FLethesArea* Area = FLethesPlaces::Get(Sim->GetDataDirectory()).Site(FName(*First));
				Map->Go(Area != nullptr ? Area->Place : FName(*First), Area != nullptr ? Area->Id : FName());
			}
			else
			{
				Map->Pick(FName(*First));
			}
		}
		else if (Step == TEXT("tu"))
		{
			// tu:sabes, tu:casa or tu:yo, that tab of "Tu" (open with tecla:I).
			Life->ShowYou(First == TEXT("sabes") ? EGalSimSheet::Known : First == TEXT("casa") ? EGalSimSheet::Home : EGalSimSheet::Me);
		}
		else if (Step == TEXT("robos"))
		{
			TArray<FString> Picked; // robos, the card; robos:1:preguntar, whom to ask about the theft 1
			Rest.ParseIntoArray(Picked, TEXT(":"));
			if (!Life->IsTheftsOpen() || Picked.Num() < 2)
			{
				Life->ToggleThefts();
			}
			if (Picked.Num() >= 2)
			{
				Life->PickTheft({Picked[0], FName(*Picked[1]), FString()});
			}
		}
		else if (Step == TEXT("respuesta"))
		{
			Life->Answer(Id);
		}
		else if (Step == TEXT("elegir"))
		{
			GetSim()->SendCommand(FString::Printf(TEXT("elegir %d"), Id));
		}
		else if (Step == TEXT("orden"))
		{
			GetSim()->SendCommand(Rest.Replace(TEXT("_"), TEXT(" ")));
		}
		return;
	}
	if (Step == TEXT("encargar"))
	{
		// encargar:59, her sheet with what can be asked of her.
		Select(EGalSimSheet::Person, Id);
		Gestor->AskErrand();
	}
	else if (Step == TEXT("cosas"))
	{
		// cosas, to the log and the screen: what a click on each heap and trail in view would open; the last one is opened.
		const APlayerController* Player = GetOwningPlayerController();
		TArray<FVector> Points;
		for (TActorIterator<ALethesHeaps> It(GetWorld()); It; ++It)
		{
			for (const ALethesHeaps::FHeap& Heap : It->GetHeaps())
			{
				Points.Add(Heap.At + FVector(0.0, 0.0, 40.0));
			}
		}
		for (TActorIterator<ALethesTracks> It(GetWorld()); It; ++It)
		{
			Points.Add(It->GetStart());
		}
		for (const FVector& Point : Points)
		{
			FVector2D Pixel;
			FName ThingPanel;
			FName ThingTab;
			EGalSimSheet Kind = EGalSimSheet::Person;
			int32 Picked = 0;
			if (Player != nullptr && Player->ProjectWorldLocationToScreen(Point, Pixel, false))
			{
				const bool bCovered = PickAt(Pixel, Kind, Picked);
				const bool bThing = (!bCovered || Kind == EGalSimSheet::Work) && PickThing(Pixel, bCovered ? Picked : 0, ThingPanel, ThingTab);
				UE_LOG(LogTemp, Display, TEXT("Lethes: cosa en %.0f, %.0f: %s%s"), Pixel.X, Pixel.Y, bThing ? *(ThingPanel.ToString() + TEXT("/") + ThingTab.ToString()) : TEXT("nada"),
					bCovered ? TEXT(" (hay alguien o una casa encima)") : TEXT(""));
				if (bThing)
				{
					Gestor->OpenAt(ThingPanel, ThingTab);
				}
			}
		}
	}
	else if (Step == TEXT("papel"))
	{
		// papel, with the sheet of a person open: her part if they come to steal.
		Gestor->AskRole();
	}
	else if (Step == TEXT("persona"))
	{
		Select(EGalSimSheet::Person, Id);
	}
	else if (Step == TEXT("menu"))
	{
		Gestor->ShowPersonMenu(Id);
	}
	else if (Step == TEXT("casa") && Snapshot.IsValid() && Snapshot->Houses.Num() > 0)
	{
		Select(EGalSimSheet::House, Id != 0 ? Id : Snapshot->Houses[0].House);
	}
	else if (Step == TEXT("obra") && Snapshot.IsValid() && Snapshot->Works.Num() > 0)
	{
		Select(EGalSimSheet::Work, Id != 0 ? Id : Snapshot->Works[0].Id);
	}
	else if (Step == TEXT("rebano") && Snapshot.IsValid() && Snapshot->Houses.Num() > 0)
	{
		Select(EGalSimSheet::Herd, Id != 0 ? Id : Snapshot->Houses[0].House);
	}
	else if (Step == TEXT("robo"))
	{
		TArray<FString> Picked; // robo:1:preguntar:4, in the tab of the thefts
		Rest.ParseIntoArray(Picked, TEXT(":"));
		Picked.SetNum(3);
		Gestor->PickTheft(Picked[0], FName(*Picked[1]), Picked[2]);
	}
	else if (Step == TEXT("pestana"))
	{
		Gestor->ShowTab(FName(*Rest));
	}
	else if (Step == TEXT("orden"))
	{
		Gestor->RunCommand(Rest.Replace(TEXT("_"), TEXT(" ")));
	}
	else if (Step == TEXT("clic"))
	{
		// What a click on every person in view would pick: herself, or somebody or something in front of her.
		int32 Seen = 0;
		int32 Right = 0;
		int32 Other = 0;
		int32 Width = 0;
		int32 Height = 0;
		GetOwningPlayerController()->GetViewportSize(Width, Height);
		for (const FGalSimPerson& Person : Snapshot.IsValid() ? Snapshot->People : TArray<FGalSimPerson>())
		{
			FVector At;
			FVector2D Pixel;
			if (!WhereIs(EGalSimSheet::Person, Person.Id, At) ||
				!GetOwningPlayerController()->ProjectWorldLocationToScreen(At + FVector(0.0, 0.0, 90.0), Pixel) || Pixel.X < 0.0 || Pixel.Y < 0.0 ||
				Pixel.X >= Width || Pixel.Y >= Height)
			{
				continue;
			}
			++Seen;
			EGalSimSheet Kind = EGalSimSheet::Person;
			int32 Picked = 0;
			const bool bHit = PickAt(Pixel, Kind, Picked);
			Right += bHit && Kind == EGalSimSheet::Person && Picked == Person.Id ? 1 : 0;
			Other += bHit && (Kind != EGalSimSheet::Person || Picked != Person.Id) ? 1 : 0;
		}
		UE_LOG(LogTemp, Display, TEXT("Lethes: clic en %d personas a la vista: %d ella misma, %d otra cosa, %d nada"), Seen, Right,
			Other, Seen - Right - Other);
	}
	else if (Step == TEXT("datos"))
	{
		// What the interface does not draw yet (docs/tareas-pc.md 3.28 and 3.34): twice in the line, as the larder is
		// read once it is watched.
		const FGalSimSitesView Sites = Sim->GetSites();
		int32 Marked = 0;
		int32 WithWords = 0;
		for (const FGalSimSitePlot& Plot : Sites.Plots)
		{
			Marked += Plot.Rank > 0 ? 1 : 0;
			WithWords += Plot.StateWord.IsEmpty() ? 0 : 1;
		}
		UE_LOG(LogTemp, Display, TEXT("Lethes: sitios de %d casas, %d solares, %d marcados, %d con palabra de estado"), Sites.Houses.Num(),
			Sites.Plots.Num(), Marked, WithWords);
		const FGalSimLarderView Larder = Sim->GetLarderView();
		UE_LOG(LogTemp, Display, TEXT("Lethes: despensa %s, %d tarjetas, %d clases, %d dias y %d semanas de historia; siega: %s; foto en %.2f ms"),
			Larder.bValid ? TEXT("leida") : TEXT("sin leer"), Larder.Cards.Num(), Larder.Categories.Num(), Larder.CastroDaily.Num(),
			Larder.CastroWeekly.Num(), *Larder.Harvest, Sim->GetLastReadMilliseconds());
		FGalSimLarderWatch Watch;
		Watch.bOn = true;
		GetSim()->WatchLarder(Watch);
	}
	else if (Step == TEXT("aviso"))
	{
		GetSim()->SetSpeedMode(EGalSimSpeed::UntilWarning); // once more, to get some weeks ahead
	}
	else if (Step == TEXT("campo"))
	{
		// campo:agra_de_abajo, that site from 60 m up; campo:agra_de_abajo:12, from 12 m.
		FString Label = Rest;
		FString High;
		Rest.Split(TEXT(":"), &Label, &High);
		const int32 Site = Snapshot.IsValid() ? Snapshot->SiteLabels.IndexOfByKey(FName(*Label)) : INDEX_NONE;
		if (ALethesCameraPawn* Pawn = Site != INDEX_NONE ? CameraPawn() : nullptr)
		{
			Pawn->FollowPerson(0);
			Pawn->LookFrom(Snapshot->SiteWorkPointsCm[Site], (High.IsEmpty() ? 60.0 : FCString::Atof(*High)) * 100.0, -35.0);
		}
	}
	else if (Step == TEXT("hora"))
	{
		// hora:21.5, the light of that hour of the sun until another one; hora:-1, the clock's again.
		if (TActorIterator<ALethesScene> Scene(GetWorld()); Scene && Scene->GetSky() != nullptr)
		{
			Scene->GetSky()->SetTestHour(FCString::Atod(*Rest));
		}
	}
	else if (Step == TEXT("croa"))
	{
		// croa:14, the middle of the croa from 14 m.
		if (CameraPawn() != nullptr)
		{
			CameraPawn()->FollowPerson(0);
			CameraPawn()->LookFrom(CameraPawn()->LookAtOnStart, FMath::Max(Id, 5) * 100.0, -32.0);
		}
	}
	else if (Step == TEXT("corro"))
	{
		// corro:9, the clearing where the assembly gathers from 9 m; the camera frames whom the cards do not hide.
		TActorIterator<ALethesScene> Scene(GetWorld());
		if (Scene && CameraPawn() != nullptr)
		{
			CameraPawn()->FollowPerson(0);
			CameraPawn()->LookFrom(Scene->RingGround(FLethesPlaces::Get(GetSim()->GetDataDirectory())), FMath::Max(Id, 3) * 100.0, -42.0);
		}
	}
	else if (Step == TEXT("pleito"))
	{
		// pleito:9, the dispute talked over this evening from 9 m, opposite the door of who mediates and a little to one side.
		TActorIterator<ALethesScene> Scene(GetWorld());
		FVector Where;
		double Yaw = 0.0;
		const bool bMeets = Scene && Scene->MeetingPlace(Where, Yaw);
		if (bMeets && CameraPawn() != nullptr)
		{
			const FVector Eye = Where + FRotator(0.0, Yaw + 20.0, 0.0).Vector() * FMath::Max(Id, 3) * 100.0 + FVector(0.0, 0.0, 120.0 + 25.0 * FMath::Max(Id, 3));
			CameraPawn()->FollowPerson(0);
			CameraPawn()->SetTestView(Eye, (Where + FVector(0.0, 0.0, 90.0) - Eye).Rotation());
		}
		UE_LOG(LogTemp, Display, TEXT("Lethes: pleito a la vista: %s"), bMeets ? TEXT("si") : TEXT("no hay reunion"));
	}
	else if (Step == TEXT("res"))
	{
		// res:4, who leads a beast to another house now, from 4 m at her side.
		TActorIterator<ALethesScene> Scene(GetWorld());
		const ALethesPerson* Who = Scene ? Scene->LeadsBeast() : nullptr;
		if (Who != nullptr && CameraPawn() != nullptr)
		{
			const FVector On = Who->GetActorLocation() + Who->GetActorForwardVector().GetSafeNormal2D() * 60.0;
			// From the side with no hut in between: her right, her left, or a little ahead on either.
			FVector Eye = On;
			for (const double Turn : {90.0, -90.0, 45.0, -45.0, 135.0, -135.0, 0.0, 180.0})
			{
				const FVector Side = FRotator(0.0, Who->GetActorRotation().Yaw + Turn, 0.0).Vector() * FMath::Max(Id, 2) * 100.0 + FVector(0.0, 0.0, 190.0);
				const bool bClear = !ALethesAnimal::Obstacles.ContainsByPredicate([&On, &Side](const FVector& Hut)
				{
					return FMath::PointDistToSegment(FVector(Hut.X, Hut.Y, 0.0), FVector(On.X, On.Y, 0.0), FVector(On.X + Side.X, On.Y + Side.Y, 0.0)) < Hut.Z;
				});
				if (bClear || Eye.Equals(On))
				{
					Eye = On + Side;
				}
				if (bClear)
				{
					break;
				}
			}
			CameraPawn()->FollowPerson(0);
			CameraPawn()->SetTestView(Eye, (On + FVector(0.0, 0.0, 70.0) - Eye).Rotation());
		}
		UE_LOG(LogTemp, Display, TEXT("Lethes: con una res de la cuerda, persona %d"), Who != nullptr ? Who->GetPersonId() : 0);
	}
	else if (Step == TEXT("carga") || Step == TEXT("gesto"))
	{
		// gesto:3:encogido, the first one on her spot at that gesture, from 3 m.
		FString Gesture;
		if (Step == TEXT("gesto"))
		{
			Rest.Split(TEXT(":"), nullptr, &Gesture);
			Gesture = TEXT("A_Gesto_") + Gesture;
		}
		// carga:4, the first one with a full basket of another house, or carga:4:haz, the bundle of wood, or carga:4:lanza, a spear, from 4 m, at her side and
		// ahead of her on her way.
		int32 Loaded = 0;
		FVector Eye;
		FRotator Look;
		FString What;
		for (TActorIterator<ALethesPerson> It(GetWorld()); It && Loaded == 0; ++It)
		{
			if (!Gesture.IsEmpty() ? It->GetGestureName() == Gesture && It->IsInPlace() && !It->IsHidden()
				: It->GetTool() == (Rest.EndsWith(TEXT(":haz")) ? TEXT("SM_Haz_Lena") : Rest.EndsWith(TEXT(":lanza")) ? TEXT("SM_Herr_Lanza") : TEXT("SM_Cesto_Espalda_Lleno")))
			{
				Loaded = It->GetPersonId();
				What = (Gesture.IsEmpty() ? It->GetTool() : Gesture) + TEXT(", ") + It->GetPlayingName();
				const FVector Ahead = It->GetActorForwardVector().GetSafeNormal2D();
				const FVector Beside = It->GetActorRightVector().GetSafeNormal2D();
				const FVector On = It->GetActorLocation() + Ahead * (!Gesture.IsEmpty() ? 60.0 : It->IsInPlace() ? 0.0 : 380.0);
				Eye = On + Beside * FMath::Max(Id, 2) * 100.0 + FVector(0.0, 0.0, 170.0);
				Look = (On + FVector(0.0, 0.0, 100.0) - Eye).Rotation();
			}
		}
		if (Loaded != 0 && CameraPawn() != nullptr)
		{
			CameraPawn()->SetTestView(Eye, Look);
		}
		int32 AtGesture = 0;
		for (TActorIterator<ALethesPerson> It(GetWorld()); It && !Gesture.IsEmpty(); ++It)
		{
			AtGesture += It->GetGestureName() == Gesture ? 1 : 0;
		}
		UE_LOG(LogTemp, Display, TEXT("Lethes: con carga, persona %d (%s); con el gesto, %d; durmieron con frio, %d"), Loaded, *What, AtGesture,
			Snapshot.IsValid() && Snapshot->Dawn.bValid ? Snapshot->Dawn.SleptCold.Num() : -1);
	}
	else if (Step == TEXT("quien"))
	{
		// quien:10, whom the camera goes to at 10 m: the first grown person at work in a field.
		static const FName Fields(TEXT("campos"));
		const FGalSimPerson* Someone = Snapshot.IsValid() ? Snapshot->People.FindByPredicate([Sim](const FGalSimPerson& One)
		{
			return One.AgeYears >= 14 && One.Slots.IsValidIndex(Sim->GetCurrentSlot()) && One.Slots[Sim->GetCurrentSlot()].PlaceLabel == Fields;
		}) : nullptr;
		FVector Where;
		if (Someone != nullptr && CameraPawn() != nullptr && WhereIs(EGalSimSheet::Person, Someone->Id, Where))
		{
			CameraPawn()->FollowPerson(0);
			CameraPawn()->LookFrom(Where, FMath::Max(Id, 5) * 100.0, -28.0);
		}
		UE_LOG(LogTemp, Display, TEXT("Lethes: en el campo, persona %d"), Someone != nullptr ? Someone->Id : 0);
	}
	else if (Step == TEXT("dias"))
	{
		GetSim()->SkipDays(Id); // dias:60, as fast as the worker goes
	}
	else if (Step == TEXT("momento"))
	{
		// momento:0.15, the clock at that share of the day shown (the morning of the heaps; momento:0.6, the afternoon):
		// tareas-pc.md 3.39, the woodpile that grows by day.
		GetSim()->JumpInDayForTest(FCString::Atof(*Rest));
	}
	else if (Step == TEXT("interior"))
	{
		// interior:4:noche, a finished hut of 4 or 5 m made for the test, seen from the door; interior:4:noche:puerta,
		// from the back towards the door; interior:real, the first hut where somebody sleeps, as it is now.
		TArray<FString> Parts;
		Rest.ParseIntoArray(Parts, TEXT(":"));
		TActorIterator<ALethesScene> Scene(GetWorld());
		ALethesHut* Hut = nullptr;
		if (Scene && Parts.Num() > 0)
		{
			ELethesInside State = ELethesInside::Day;
			if (Parts.Num() > 1)
			{
				FLethesInterior::StateOf(Parts[1], State);
			}
			Hut = Parts[0] == TEXT("real") ? Scene->AnyLivedIn() : Scene->ShowSample(FCString::Atof(*Parts[0]) * 100.0f, State);
		}
		ALethesCameraPawn* Pawn = Cast<ALethesCameraPawn>(GetOwningPawn());
		if (Hut != nullptr && Pawn != nullptr)
		{
			const bool bToDoor = Parts.Last() == TEXT("puerta");
			const double Radius = Hut->GetDiameterCm() * 0.5;
			const FVector Eyes = Hut->GetActorTransform().TransformPosition(FVector(bToDoor ? -Radius * 0.55 : Radius * 0.8, 0.0, 155.0 + Hut->GetFloorCm()));
			const bool bOutside = Parts.Last() == TEXT("fuera"); // eight metres in front of the door
			Pawn->SetTestView(bOutside ? Hut->GetActorTransform().TransformPosition(FVector(Radius + 800.0, 300.0, 300.0)) : Eyes,
				FRotator(bOutside ? -12.0 : -20.0, Hut->GetActorRotation().Yaw + (bToDoor ? 0.0 : bOutside ? 195.0 : 180.0), 0.0));
		}
		UE_LOG(LogTemp, Display, TEXT("Lethes: interior de prueba %s: %s"), *Rest, Hut != nullptr ? TEXT("a la vista") : TEXT("SIN CABANA"));
	}
	else if (Step == TEXT("sitios"))
	{
		OpenSites(true); // then sitio:5 puts the cursor on the site 5 and dar:5 gives it
	}
	else if (Step == TEXT("tarjeta"))
	{
		Cards->TourStep(Rest); // tarjeta:porque, tarjeta:como, tarjeta:siguiente, tarjeta:2 (its second button)
	}
	else if (Step == TEXT("sitio"))
	{
		TourSite = Id;
		FVector Top;
		ALethesCameraPawn* Pawn = CameraPawn();
		if (Rest.EndsWith(TEXT(":cerca")) && Pawn != nullptr && SitesOnGround != nullptr && SitesOnGround->TopOf(Id, Top))
		{
			TourSite = 0; // the stakes and the cord, with no hut over them
			Pawn->SetTestView(Top + FVector(-520.0, -260.0, 190.0), FRotator(-22.0, 26.0, 0.0));
		}
	}
	else if (Step == TEXT("arriba"))
	{
		LookAtZones();
	}
	else if (Step == TEXT("zona") && Snapshot.IsValid())
	{
		// zona:veiga_del_rio, the site chosen; zona:veiga_del_rio:campo, with the houses to offer it to; zona:x:cerca, down to it.
		FString Label = Rest;
		FString How;
		Rest.Split(TEXT(":"), &Label, &How);
		ZoneSite = Snapshot->SiteLabels.IndexOfByKey(FName(*Label));
		Gestor->CloseSheet();
		if (How == TEXT("campo"))
		{
			ZonesWords->Refresh(Snapshot, ZoneSite, true);
			ZonesWords->Offer(0);
		}
		ALethesCameraPawn* Pawn = CameraPawn();
		if (How == TEXT("cerca") && Pawn != nullptr && Snapshot->SiteWorkPointsCm.IsValidIndex(ZoneSite))
		{
			Pawn->LookFrom(Snapshot->SiteWorkPointsCm[ZoneSite], 600.0, -35.0);
		}
		// What a click on the work point of each site would choose.
		int32 Right = 0;
		for (int32 Site = 0; Site < Snapshot->SiteWorkPointsCm.Num(); ++Site)
		{
			const FVector& Point = Snapshot->SiteWorkPointsCm[Site];
			Right += ZonesOnGround->SiteAt(FVector2D(Point.X, Point.Y)) == Site ? 1 : 0;
		}
		UE_LOG(LogTemp, Display, TEXT("Lethes: zonas, sitio %d (%s); %d de %d sitios en su punto de trabajo; %d zonas"), ZoneSite, *Label, Right,
			Snapshot->SiteWorkPointsCm.Num(), Snapshot->Zones.Zones.Num());
	}
	else if (Step == TEXT("dar"))
	{
		GiveSite(Id);
	}
	else if (Step == TEXT("huellas"))
	{
		// huellas:3, the newest trail from 3 m above it and looking along it; huellas:3:0, as if it were fresh (1 worn, 2 wiped).
		TActorIterator<ALethesScene> Scene(GetWorld());
		ALethesTracks* Trail = Scene ? Scene->NewestTracks() : nullptr;
		FString Step_;
		if (Trail != nullptr && Rest.Split(TEXT(":"), nullptr, &Step_))
		{
			Trail->SetWear(FCString::Atoi(*Step_));
		}
		ALethesCameraPawn* Pawn = CameraPawn();
		if (Trail != nullptr && Pawn != nullptr)
		{
			const double High = FMath::Max(Id, 1) * 100.0;
			const FVector On = Trail->GetStart() - Trail->GetAhead() * High;
			const double Ground = LethesGround::Z(GetWorld(), On.X, On.Y, On.Z, this);
			Pawn->SetTestView(FVector(On.X, On.Y, Ground + High), FRotator(-40.0, Trail->GetAhead().Rotation().Yaw, 0.0));
		}
		UE_LOG(LogTemp, Display, TEXT("Lethes: huellas a la vista: %s"), Trail != nullptr ? TEXT("si") : TEXT("NO HAY"));
	}
	else if (Step == TEXT("mano"))
	{
		// mano, the first grown person who carries something; mano:SM_Herr_Hoz, someone with that in her hand.
		ALethesPerson* Bearer = nullptr;
		int32 Carrying = 0;
		for (TActorIterator<ALethesPerson> It(GetWorld()); It; ++It)
		{
			Carrying += It->GetTool().IsEmpty() ? 0 : 1;
			const FGalSimPerson* Person = Snapshot.IsValid() ? Snapshot->People.FindByPredicate([&It](const FGalSimPerson& One) { return One.Id == It->GetPersonId(); }) : nullptr;
			if (Bearer == nullptr && Person != nullptr && Person->AgeYears >= 18 && (!Rest.IsEmpty() || !It->GetTool().IsEmpty()))
			{
				Bearer = *It;
			}
		}
		if (Bearer != nullptr && !Rest.IsEmpty())
		{
			Bearer->SetTool(Rest);
		}
		ALethesCameraPawn* Pawn = CameraPawn();
		if (Bearer != nullptr && Pawn != nullptr)
		{
			const FTransform Body = Bearer->GetActorTransform();
			const FVector Eyes = Body.TransformPosition(FVector(190.0, 150.0, 120.0));
			Pawn->SetTestView(Eyes, (Body.TransformPosition(FVector(0.0, 0.0, 85.0)) - Eyes).Rotation());
		}
		UE_LOG(LogTemp, Display, TEXT("Lethes: recorrido, %d personas con algo en la mano o a la espalda; a la vista: %s"), Carrying,
			Bearer != nullptr ? *Bearer->GetTool() : TEXT("nadie"));
	}
	else if (Step == TEXT("gestos"))
	{
		// gestos, the grown people in a row on the croa, each at one of the gestures; gestos:7, the next seven.
		TActorIterator<ALethesScene> Scene(GetWorld());
		static const TCHAR* const Names[] = {TEXT("trabajar"), TEXT("moler"), TEXT("cavar"), TEXT("segar"), TEXT("cortar_lena"), TEXT("amasar_barro"),
			TEXT("poner_postes"), TEXT("sentarse_fuego"), TEXT("comer"), TEXT("sentarse_banco"), TEXT("cuidar_ganado"), TEXT("cuidar_nino"), TEXT("acarrear"), TEXT("dormir")};
		ALethesCameraPawn* Pawn = CameraPawn();
		int32 Place = 0;
		for (TActorIterator<ALethesPerson> It(GetWorld()); It && Scene && Pawn != nullptr && Place < 7 && Id + Place < UE_ARRAY_COUNT(Names); ++It)
		{
			const FGalSimPerson* Person = Snapshot.IsValid() ? Snapshot->People.FindByPredicate([&It](const FGalSimPerson& One) { return One.Id == It->GetPersonId(); }) : nullptr;
			if (Person == nullptr || Person->AgeYears < 16)
			{
				continue;
			}
			const FName Gesture(Names[Id + Place]);
			const FVector At(Pawn->LookAtOnStart.X + 700.0, Pawn->LookAtOnStart.Y + (Place - 3) * 170.0, Pawn->LookAtOnStart.Z);
			It->SetFacing(static_cast<float>(-150.0));
			It->SetGesture(Scene->AnimationFor(Gesture));
			It->SetTool(FLethesGestures::Get().ObjectOf(Gesture, NAME_None));
			It->GoTo(At, NAME_None, true, false, FLethesPlaces::Get(Sim->GetDataDirectory()));
			++Place;
		}
		if (Pawn != nullptr)
		{
			const FVector Row(Pawn->LookAtOnStart.X + 700.0, Pawn->LookAtOnStart.Y, Pawn->LookAtOnStart.Z);
			const double Ground = LethesGround::Z(GetWorld(), Row.X, Row.Y, Row.Z, this);
			Pawn->SetTestView(FVector(Row.X - 760.0, Row.Y, Ground + 230.0), FRotator(-10.0, 0.0, 0.0));
		}
	}
	else if (Step == TEXT("gesto"))
	{
		// gesto:cavar, one grown person at that gesture, close; gesto:hilar:mujer, a woman.
		FString Named = Rest, Whom;
		Rest.Split(TEXT(":"), &Named, &Whom);
		TActorIterator<ALethesScene> Scene(GetWorld());
		ALethesCameraPawn* Pawn = CameraPawn();
		for (TActorIterator<ALethesPerson> It(GetWorld()); It && Scene && Pawn != nullptr; ++It)
		{
			const FGalSimPerson* Person = Snapshot.IsValid() ? Snapshot->People.FindByPredicate([&It](const FGalSimPerson& One) { return One.Id == It->GetPersonId(); }) : nullptr;
			if (Person == nullptr || Person->AgeYears < 18 || (Whom == TEXT("mujer") && Person->bMale))
			{
				continue;
			}
			const FVector At(Pawn->LookAtOnStart.X + 700.0, Pawn->LookAtOnStart.Y, Pawn->LookAtOnStart.Z);
			It->SetFacing(-125.0f);
			It->SetGesture(Scene->AnimationFor(FName(*Named)));
			It->SetTool(FLethesGestures::Get().ObjectOf(FName(*Named), NAME_None));
			It->SetCloak(false); // at work
			It->GoTo(At, NAME_None, true, false, FLethesPlaces::Get(Sim->GetDataDirectory()));
			const double Ground = LethesGround::Z(GetWorld(), At.X, At.Y, At.Z, this);
			Pawn->SetTestView(FVector(At.X - 250.0, At.Y, Ground + 135.0), FRotator(-10.0, 0.0, 0.0));
			break;
		}
	}
	else if (Step == TEXT("fila"))
	{
		// fila, seven people (children too) standing in a row, whole and close, with the cloak; fila:7, the next seven; fila:7:180,
		// from behind; fila:7:0:0, without the cloak; fila:7:0:1:1, walking on the spot.
		TArray<FString> Parts;
		Rest.ParseIntoArray(Parts, TEXT(":"), false);
		int32 Skip = Parts.IsValidIndex(0) ? FCString::Atoi(*Parts[0]) : 0;
		const float Turn = Parts.IsValidIndex(1) ? FCString::Atof(*Parts[1]) : 0.0f;
		const bool bWithCloak = !Parts.IsValidIndex(2) || FCString::Atoi(*Parts[2]) != 0;
		ALethesCameraPawn* Pawn = CameraPawn();
		int32 Place = 0;
		for (TActorIterator<ALethesPerson> It(GetWorld()); It && Pawn != nullptr; ++It)
		{
			const FGalSimPerson* Person = Snapshot.IsValid() ? Snapshot->People.FindByPredicate([&It](const FGalSimPerson& One) { return One.Id == It->GetPersonId(); }) : nullptr;
			if (Person == nullptr || Person->AgeYears < 5 || Skip-- > 0 || Place >= 7)
			{
				// Out of the picture, behind the camera: the row before stood in the same places.
				It->GoTo(FVector(Pawn->LookAtOnStart.X - 1500.0, Pawn->LookAtOnStart.Y + 40.0 * It->GetPersonId(), Pawn->LookAtOnStart.Z), NAME_None, true, false, FLethesPlaces::Get(Sim->GetDataDirectory()));
				continue;
			}
			It->SetAsleep(false);
			It->SetFacing(FRotator::NormalizeAxis(Turn + 180.0f));
			It->SetGesture(Parts.IsValidIndex(3) && FCString::Atoi(*Parts[3]) != 0 ? It->GetWalk() : nullptr);
			It->SetTool(FString());
			It->SetCloak(bWithCloak);
			It->GoTo(FVector(Pawn->LookAtOnStart.X + 700.0, Pawn->LookAtOnStart.Y + (Place - 3) * 95.0, Pawn->LookAtOnStart.Z), NAME_None, true, false, FLethesPlaces::Get(Sim->GetDataDirectory()));
			++Place;
		}
		if (Pawn != nullptr)
		{
			const FVector Row(Pawn->LookAtOnStart.X + 700.0, Pawn->LookAtOnStart.Y, Pawn->LookAtOnStart.Z);
			const double Ground = LethesGround::Z(GetWorld(), Row.X, Row.Y, Row.Z, this);
			Pawn->SetTestView(FVector(Row.X - 400.0, Row.Y, Ground + 115.0), FRotator(-4.0, 0.0, 0.0));
		}
	}
	else if (Step == TEXT("cara"))
	{
		// cara:3, the fourth grown person, standing, from the front and close; cara:3:270, turned that much (270, from her right).
		FString Who, Turned;
		const float Turn = Rest.Split(TEXT(":"), &Who, &Turned) ? FCString::Atof(*Turned) : 0.0f;
		TActorIterator<ALethesScene> Scene(GetWorld());
		ALethesCameraPawn* Pawn = CameraPawn();
		int32 Left = FCString::Atoi(*Rest);
		for (TActorIterator<ALethesPerson> It(GetWorld()); It && Scene && Pawn != nullptr; ++It)
		{
			const FGalSimPerson* Person = Snapshot.IsValid() ? Snapshot->People.FindByPredicate([&It](const FGalSimPerson& One) { return One.Id == It->GetPersonId(); }) : nullptr;
			if (Person == nullptr || Person->AgeYears < 18 || Left-- > 0)
			{
				continue;
			}
			const FVector At(Pawn->LookAtOnStart.X + 700.0, Pawn->LookAtOnStart.Y + 300.0 * FCString::Atoi(*Rest), Pawn->LookAtOnStart.Z);
			It->SetFacing(FRotator::NormalizeAxis(Turn - 150.0f));
			It->SetGesture(nullptr);
			It->SetTool(FString());
			It->GoTo(At, NAME_None, true, false, FLethesPlaces::Get(Sim->GetDataDirectory()));
			const double Ground = LethesGround::Z(GetWorld(), At.X, At.Y, At.Z, this);
			Pawn->SetTestView(FVector(At.X - 130.0, At.Y, Ground + 140.0), FRotator(-4.0, 0.0, 0.0));
			break;
		}
	}
	else if (Step == TEXT("filtro") || Step == TEXT("ir") || Step == TEXT("abrir"))
	{
		// The Cronica (tareas-pc.md 3.41): filtro:1 (mi casa), abrir:0 (unfold the first), ir:0 («Ir alli» of the first).
		Gestor->ChronicleForTest(FName(*Step), Id);
	}
	else if (Step == TEXT("cerrar"))
	{
		ZoneSite = -1;
		CloseSites(false);
		Gestor->HideMenu();
		Gestor->CloseSheet();
		Gestor->TogglePanel(NAME_None);
	}
	else
	{
		Gestor->TogglePanel(FName(*Step));
	}
}

void ALethesHud::Select(EGalSimSheet Kind, int32 Id)
{
	if (Gestor == nullptr || Id == 0)
	{
		return;
	}
	Gestor->ShowSheet(Kind, Id);
	Gestor->MarkAsked(FApp::GetCurrentTime());
	if (UGalSimSubsystem* Sim = GetSim())
	{
		// At once, not on the next frame: the worker publishes the sheet on the same day (U2 criterion 5).
		Watching = Gestor->WatchedSheets();
		Sim->WatchSheets(Watching);
	}
}

void ALethesHud::Follow(int32 PersonId)
{
	if (ALethesCameraPawn* Pawn = CameraPawn())
	{
		Pawn->FollowPerson(PersonId);
	}
}

void ALethesHud::Lead(int32 PersonId)
{
	// The text says no to who is under twelve or not of the castro, and why; its answer shows below.
	if (GetSim() != nullptr && !GetSim()->IsLife() && PersonId != 0)
	{
		GetSim()->SendCommand(FString::Printf(TEXT("llevar %d"), PersonId));
	}
}

void ALethesHud::LeadChosen()
{
	const ALethesCameraPawn* Pawn = CameraPawn();
	const int32 Followed = Pawn != nullptr ? Pawn->GetFollowedPersonId() : 0;
	const int32 Id = Gestor->SheetPerson() != 0 ? Gestor->SheetPerson() : Followed != 0 ? Followed : LastLed;
	if (Id == 0)
	{
		Gestor->Say(LethesUi::LabelString(TEXT("llevar_a_quien")));
		return;
	}
	Lead(Id);
}

void ALethesHud::GoUp()
{
	if (GetSim() != nullptr && GetSim()->IsLedInCommon())
	{
		GetSim()->SendCommand(TEXT("soltar"));
	}
}

bool ALethesHud::WhereIs(EGalSimSheet Kind, int32 Id, FVector& OutLocation) const
{
	UWorld* World = GetWorld();
	const UGalSimSubsystem* Sim = GetSim();
	if (World == nullptr)
	{
		return false;
	}
	const auto Person = [World](int32 PersonId, FVector& Out) -> bool
	{
		for (TActorIterator<ALethesPerson> It(World); It; ++It)
		{
			if (It->GetPersonId() == PersonId)
			{
				Out = It->GetActorLocation();
				return true;
			}
		}
		return false;
	};
	const auto Hut = [World](int32 WorkId, FVector& Out) -> bool
	{
		for (TActorIterator<ALethesHut> It(World); It; ++It)
		{
			if (It->GetWorkId() == WorkId)
			{
				Out = It->GetActorLocation();
				return true;
			}
		}
		return false;
	};
	const FGalSimSnapshotPtr Snapshot = Sim != nullptr ? Sim->GetSnapshot() : FGalSimSnapshotPtr();
	switch (Kind)
	{
		case EGalSimSheet::Person:
			return Person(Id, OutLocation);
		case EGalSimSheet::House:
		case EGalSimSheet::Herd:
		{
			// Where the house sleeps (its dwelling), else one of its people.
			if (!Snapshot.IsValid())
			{
				return false;
			}
			for (const FGalSimPerson& Member : Snapshot->People)
			{
				if (Member.Household == Id && Member.SleepsInWork != 0 && Hut(Member.SleepsInWork, OutLocation))
				{
					return true;
				}
			}
			for (const FGalSimPerson& Member : Snapshot->People)
			{
				if (Member.Household == Id && Person(Member.Id, OutLocation))
				{
					return true;
				}
			}
			return false;
		}
		case EGalSimSheet::Work:
		{
			if (Hut(Id, OutLocation))
			{
				return true;
			}
			if (Snapshot.IsValid() && Snapshot->Works.IsValidIndex(Id - 1))
			{
				const FVector2D Plan = Snapshot->Works[Id - 1].PositionCm;
				const ALethesCameraPawn* Pawn = CameraPawn();
				const double Guess = Pawn != nullptr ? Pawn->LookAtOnStart.Z : 0.0;
				OutLocation = FVector(Plan.X, Plan.Y, LethesGround::Z(World, Plan.X, Plan.Y, Guess, this));
				return true;
			}
			return false;
		}
		default:
			return false;
	}
}

void ALethesHud::FocusOn(EGalSimSheet Kind, int32 Id)
{
	ALethesCameraPawn* Pawn = CameraPawn();
	if (Pawn == nullptr)
	{
		return;
	}
	FVector Location = Pawn->LookAtOnStart; // the croa (the assembly meets there)
	if (Id != 0 && !WhereIs(Kind, Id, Location))
	{
		return;
	}
	Pawn->FollowPerson(0);
	Pawn->LookAt(Location);
}

void ALethesHud::GoThere(int32 Who, bool bHouse, int32 Site, int32 House)
{
	ALethesCameraPawn* Pawn = CameraPawn();
	const UGalSimSubsystem* Sim = GetSim();
	const FGalSimSnapshotPtr Snapshot = Sim != nullptr ? Sim->GetSnapshot() : FGalSimSnapshotPtr();
	if (Pawn != nullptr && Site >= 0 && Snapshot.IsValid() && Snapshot->SiteWorkPointsCm.IsValidIndex(Site))
	{
		// A site (a zone, a patch of the mountain): seen from above, as the zones are.
		Pawn->FollowPerson(0);
		Pawn->LookFrom(Snapshot->SiteWorkPointsCm[Site], 2500.0, -40.0);
		return;
	}
	FVector Unused;
	const EGalSimSheet Kind = bHouse ? EGalSimSheet::House : EGalSimSheet::Person;
	if (Who != 0 && WhereIs(Kind, Who, Unused))
	{
		FocusOn(Kind, Who);
		Select(Kind, Who);
	}
	else if (House != 0 && WhereIs(EGalSimSheet::House, House, Unused))
	{
		FocusOn(EGalSimSheet::House, House);
		Select(EGalSimSheet::House, House);
	}
}

int32 ALethesHud::FollowedPerson() const
{
	const ALethesCameraPawn* Pawn = CameraPawn();
	return Pawn != nullptr ? Pawn->GetFollowedPersonId() : 0;
}

void ALethesHud::OnWarning(int32 Cause, int32 Who)
{
	// GALSIM_WARNING_...: 9 the assembly's eve and 100 a theft (the croa and their panel); 10 food and 13 fire
	// (a house); 7 a death and 8 a mal de pecho (a person); the rest, the person or the house if there is one.
	switch (Cause)
	{
		case 9:
			FocusOn(EGalSimSheet::Assembly, 0);
			if (Gestor != nullptr)
			{
				Gestor->ClosePanels();
				Gestor->TogglePanel(FName(TEXT("asamblea")));
			}
			return;
		case 100:
			FocusOn(EGalSimSheet::Assembly, 0);
			if (Gestor != nullptr)
			{
				Gestor->ClosePanels();
				Gestor->TogglePanel(FName(TEXT("zonas")));
			}
			return;
		case 10:
		case 13:
			FocusOn(EGalSimSheet::House, Who);
			Select(EGalSimSheet::House, Who);
			return;
		case 103:
			if (!OpenCard(EGalSimCardSource::Sites))
			{
				OpenSites(true);
			}
			return;
		case 105: // a dispute between houses: its card
			if (!OpenCard(EGalSimCardSource::Plea, Who))
			{
				FocusOn(EGalSimSheet::Assembly, 0);
			}
			return;
		case 101: // more is known of a theft
		case 104: // a party went to their castro
			if (Gestor != nullptr)
			{
				Gestor->ClosePanels();
				Gestor->TogglePanel(FName(TEXT("zonas")));
				Gestor->ShowTab(FName(TEXT("robos")));
			}
			return;
		default:
		{
			FVector Unused;
			if (Who != 0 && WhereIs(EGalSimSheet::Person, Who, Unused))
			{
				FocusOn(EGalSimSheet::Person, Who);
				Select(EGalSimSheet::Person, Who);
			}
			else if (Who != 0 && WhereIs(EGalSimSheet::House, Who, Unused))
			{
				FocusOn(EGalSimSheet::House, Who);
				Select(EGalSimSheet::House, Who);
			}
			return;
		}
	}
}

bool ALethesHud::PickAt(const FVector2D& Mouse, EGalSimSheet& OutKind, int32& OutId) const
{
	const APlayerController* Player = GetOwningPlayerController();
	UWorld* World = GetWorld();
	if (Player == nullptr || World == nullptr || Player->PlayerCameraManager == nullptr)
	{
		return false;
	}
	const FVector Right = FRotationMatrix(Player->PlayerCameraManager->GetCameraRotation()).GetScaledAxis(EAxis::Y);
	double Best = 1.0e9;
	bool bFound = false;
	// A disc round a centre, its radius in cm projected to pixels (never under MinPickPixels); a lower rank wins
	// whatever the distance (people stand inside the huts' discs), then the nearer to the cursor in radii.
	const auto Try = [&](const FVector& Centre, double RadiusCm, int32 Rank, EGalSimSheet Kind, int32 Id)
	{
		FVector2D Screen;
		FVector2D Edge;
		if (!Player->ProjectWorldLocationToScreen(Centre, Screen, false) || !Player->ProjectWorldLocationToScreen(Centre + Right * RadiusCm, Edge, false))
		{
			return;
		}
		const double Radius = FMath::Max((Edge - Screen).Size(), static_cast<double>(MinPickPixels));
		const double Distance = (Screen - Mouse).Size();
		if (Distance > Radius)
		{
			return;
		}
		const double Score = Rank * 10.0 + Distance / Radius;
		if (Score < Best)
		{
			Best = Score;
			OutKind = Kind;
			OutId = Id;
			bFound = true;
		}
	};
	for (TActorIterator<ALethesPerson> It(World); It; ++It)
	{
		if (!It->IsHidden())
		{
			Try(It->GetActorLocation() + FVector(0.0, 0.0, 90.0), 55.0, 0, EGalSimSheet::Person, It->GetPersonId());
		}
	}
	for (TActorIterator<ALethesAnimal> It(World); It; ++It)
	{
		if (!It->IsHidden() && It->GetHouse() != 0)
		{
			Try(It->GetActorLocation() + FVector(0.0, 0.0, 50.0), 70.0, 1, EGalSimSheet::Herd, It->GetHouse());
		}
	}
	for (TActorIterator<ALethesHut> It(World); It; ++It)
	{
		if (!It->IsHidden() && It->GetWorkId() != 0)
		{
			Try(It->GetActorLocation() + FVector(0.0, 0.0, 150.0), FMath::Max(It->GetDiameterCm() * 0.5f, 150.0f), 2, EGalSimSheet::Work, It->GetWorkId());
		}
	}
	return bFound;
}

bool ALethesHud::PickThing(const FVector2D& Mouse, int32 Hut, FName& OutPanel, FName& OutTab) const
{
	const APlayerController* Player = GetOwningPlayerController();
	if (Player == nullptr || Player->PlayerCameraManager == nullptr)
	{
		return false;
	}
	const FVector Right = FRotationMatrix(Player->PlayerCameraManager->GetCameraRotation()).GetScaledAxis(EAxis::Y);
	const FVector Eyes = Player->PlayerCameraManager->GetCameraLocation();
	double Behind = UE_DOUBLE_BIG_NUMBER;
	for (TActorIterator<ALethesHut> It(GetWorld()); It && Hut != 0; ++It)
	{
		Behind = It->GetWorkId() == Hut ? FVector::Dist(Eyes, It->GetActorLocation()) : Behind;
	}
	double Best = 1.0;
	bool bFound = false;
	const auto Try = [&](const FVector& Centre, double RadiusCm, const TCHAR* Panel, const TCHAR* Tab)
	{
		FVector2D Screen;
		FVector2D Edge;
		if (!Player->ProjectWorldLocationToScreen(Centre, Screen, false) || !Player->ProjectWorldLocationToScreen(Centre + Right * RadiusCm, Edge, false))
		{
			return;
		}
		// From high up they are dots: the ground is what one clicks there.
		const double Radius = (Edge - Screen).Size();
		const double Away = Radius >= 4.0 ? (Screen - Mouse).Size() / FMath::Max(Radius, static_cast<double>(MinPickPixels)) : 2.0;
		if (Away < Best && FVector::Dist(Eyes, Centre) < Behind)
		{
			Best = Away;
			OutPanel = FName(Panel);
			OutTab = FName(Tab);
			bFound = true;
		}
	};
	for (TActorIterator<ALethesHeaps> It(GetWorld()); It; ++It)
	{
		for (const ALethesHeaps::FHeap& Heap : It->GetHeaps())
		{
			Try(Heap.At + FVector(0.0, 0.0, 40.0), 110.0, TEXT("castro"), Heap.bStone ? TEXT("obras") : TEXT("despensa"));
		}
	}
	for (TActorIterator<ALethesTracks> It(GetWorld()); It; ++It)
	{
		if (!It->IsHidden())
		{
			It->ForEachStretch([&Try](const FVector& From) { Try(From, 170.0, TEXT("zonas"), TEXT("robos")); });
		}
	}
	return bFound;
}

void ALethesHud::HandleMouse(double Now)
{
	APlayerController* Player = GetOwningPlayerController();
	UGalSimSubsystem* Sim = GetSim();
	if (Player == nullptr || Sim == nullptr || Sim->IsLife())
	{
		return; // in Una vida the clicks are the wheel's and the band's (ULethesLifeWidget)
	}
	// Clicks on the interface never get here: the widgets take them; these are clicks on the world.
	const bool bLeft = Player->WasInputKeyJustPressed(EKeys::LeftMouseButton);
	const bool bRight = Player->WasInputKeyJustPressed(EKeys::RightMouseButton);
	float X = 0.0f;
	float Y = 0.0f;
	if ((!bLeft && !bRight) || !Player->GetMousePosition(X, Y))
	{
		return;
	}
	const FVector2D Mouse(X, Y);
	Gestor->HideMenu();
	if (SiteHouse != 0)
	{
		if (bLeft)
		{
			GiveSite(SiteAt(Mouse));
		}
		return;
	}
	if (CardSiteHouse != 0 && bLeft)
	{
		// ADR 0099: the card of a hut chooses on the ground too (the stake under the cursor; the text checks it and its
		// card goes from the queue, as with the card's own button). Elsewhere, the click selects as always.
		const int32 Site = SiteAt(Mouse);
		if (Site != 0)
		{
			Sim->SendCommand(FString::Printf(TEXT("sitio %d %d"), CardSiteHouse, Site));
			return;
		}
	}
	EGalSimSheet Kind = EGalSimSheet::Person;
	int32 Id = 0;
	const bool bHit = PickAt(Mouse, Kind, Id);
	if (bLeft)
	{
		const bool bDouble = bHit && Kind == EGalSimSheet::Person && Id == LastClickPerson && Now - LastClickAt <= DoubleClickSeconds &&
			(Mouse - LastClickAtPixel).Size() <= DoubleClickPixels;
		if (bDouble)
		{
			Lead(Id); // menus.md 4.2, demo-unreal.md 5.3
			LastClickAt = -10.0;
			return;
		}
		LastClickAt = Now;
		LastClickAtPixel = Mouse;
		LastClickPerson = bHit && Kind == EGalSimSheet::Person ? Id : 0;
		FName ThingPanel;
		FName ThingTab;
		const bool bThing = (!bHit || Kind == EGalSimSheet::Work) && PickThing(Mouse, bHit ? Id : 0, ThingPanel, ThingTab);
		ZoneSite = !bHit && !bThing ? ZoneAt(Mouse) : -1; // the ground too, without the panel: what can be done there
		if (bHit && !bThing)
		{
			Select(Kind, Id);
		}
		else
		{
			Gestor->CloseSheet();
			if (bThing)
			{
				Gestor->OpenAt(ThingPanel, ThingTab);
			}
		}
		return;
	}
	if (bHit && Kind == EGalSimSheet::Person)
	{
		Gestor->ShowPersonMenu(Id);
	}
	else if (bHit)
	{
		Select(Kind, Id);
	}
}

void ALethesHud::HandleKeys()
{
	APlayerController* Player = GetOwningPlayerController();
	UGalSimSubsystem* Sim = GetSim();
	if (Player == nullptr || Sim == nullptr)
	{
		return;
	}
	const auto Pressed = [Player](const FKey& Key) { return Player->WasInputKeyJustPressed(Key); };
	if (Sim->IsLedInCommon() && Pressed(EKeys::Tab))
	{
		GoUp();
		return;
	}
	if (!Life->IsTyping() && !Gestor->IsTyping() && (Pressed(EKeys::F6) || Pressed(EKeys::F7)))
	{
		Sim->SendCommand(Pressed(EKeys::F6) ? TEXT("guardar") : TEXT("cargar"));
		return;
	}
	if (Sim->IsLife())
	{
		if (Life->IsTyping())
		{
			if (Pressed(EKeys::Escape))
			{
				Life->ToggleTyping();
			}
			return; // the line of orders has the keys
		}
		if (Pressed(EKeys::Enter) && !bMapOpen)
		{
			Life->ToggleTyping();
			return;
		}
		if (Pressed(EKeys::M) || (bMapOpen && Pressed(EKeys::Escape)))
		{
			ToggleMap();
			return;
		}
		if (bMapOpen)
		{
			return; // the keys of her day wait
		}
		if (Pressed(EKeys::Q))
		{
			Life->ToggleWheel();
		}
		if (Pressed(EKeys::F))
		{
			Life->Follow();
		}
		if (Pressed(EKeys::I) || (Pressed(EKeys::Escape) && Life->IsYouOpen()))
		{
			Life->ToggleYou();
		}
		if (Pressed(EKeys::R) || (Pressed(EKeys::Escape) && Life->IsTheftsOpen()))
		{
			Life->ToggleThefts();
		}
		if (Pressed(EKeys::Escape) && Life->IsWheelOpen())
		{
			Life->ToggleWheel();
		}
		if (ALethesCameraPawn* Pawn = CameraPawn())
		{
			if (Pressed(EKeys::V))
			{
				Pawn->ToggleShoulder();
			}
			if (Pressed(EKeys::E) && !Life->IsWheelOpen() && Pawn->GetLookedAtId() != 0)
			{
				Life->TalkTo(Pawn->GetLookedAtId());
			}
		}
		const FKey Answers[6] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six};
		for (int32 Index = 0; Index < 6; ++Index)
		{
			if (Pressed(Answers[Index]))
			{
				Life->Answer(Index + 1);
			}
		}
		return;
	}
	if (Gestor->IsTyping())
	{
		return; // the command line has the keys
	}
	if (Pressed(EKeys::Enter) && SiteHouse == 0)
	{
		Gestor->BeginCommand(FString()); // any other order of the text
		return;
	}
	if (Pressed(EKeys::Tab) && SiteHouse == 0)
	{
		LeadChosen();
		return;
	}
	// menus.md 12: C castro, J assembly, N zones, R chronicle; Esc closes the menu, the sheet and the panels.
	const struct
	{
		FKey Key;
		const TCHAR* Panel;
	} Panels[] = {{EKeys::C, TEXT("castro")}, {EKeys::J, TEXT("asamblea")}, {EKeys::N, TEXT("zonas")}, {EKeys::R, TEXT("cronica")}};
	for (const auto& Entry : Panels)
	{
		if (Pressed(Entry.Key) && SiteHouse == 0)
		{
			Gestor->TogglePanel(FName(Entry.Panel));
		}
	}
	if (Pressed(EKeys::Escape))
	{
		if (SiteHouse != 0)
		{
			CloseSites(false);
		}
		else if (Gestor->HasMenu())
		{
			Gestor->HideMenu();
		}
		else if (Gestor->HasSheet())
		{
			Gestor->CloseSheet();
		}
		else if (ZoneSite >= 0)
		{
			ZoneSite = -1;
		}
		else
		{
			Gestor->ClosePanels();
		}
	}
}
