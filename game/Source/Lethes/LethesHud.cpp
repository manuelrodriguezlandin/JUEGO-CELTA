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
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

#include "GalSimSubsystem.h"
#include "GalSimTestActor.h"
#include "LethesAnimal.h"
#include "LethesCameraPawn.h"
#include "LethesGround.h"
#include "LethesHudWidget.h"
#include "LethesHut.h"
#include "LethesLifeWidget.h"
#include "LethesPerson.h"
#include "LethesScene.h"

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
	if (Life != nullptr)
	{
		Life->SetHud(this);
		Life->AddToViewport(10);
		Life->SetVisibility(ESlateVisibility::Collapsed);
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
	if (Sim == nullptr || Gestor == nullptr || Life == nullptr)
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
	const double Now = FPlatformTime::Seconds();
	const bool bLife = Sim->IsLife();
	if (bLife != bWasLife || Watching.Num() == 0)
	{
		bWasLife = bLife;
		Gestor->SetVisibility(bLife ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
		Life->SetVisibility(bLife ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	const FGalSimSnapshotPtr Snapshot = Sim->GetSnapshot();
	if (bLife)
	{
		Life->Refresh(*Sim, Snapshot, Now);
	}
	else
	{
		Gestor->Refresh(*Sim, Snapshot, Now);
	}
	// What the worker reads each day for the interface (the open sheet and panel, the assembly).
	TArray<FGalSimSheetKey> Keys = bLife ? TArray<FGalSimSheetKey>() : Gestor->WatchedSheets();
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
}

void ALethesHud::Tour(double Now)
{
	constexpr double FirstSeconds = 25.0;
	constexpr double StepSeconds = 4.0;
	constexpr double ShotSeconds = 1.5; // before the next step
	if (TourNextAt < 0.0)
	{
		FString Line;
		FParse::Value(FCommandLine::Get(), TEXT("LethesRecorrido="), Line);
		Line.ParseIntoArray(TourSteps, TEXT("+"));
		TourNextAt = Now + FirstSeconds;
	}
	if (TourSteps.Num() == 0)
	{
		return;
	}
	if (!bTourShot && Now >= TourNextAt - ShotSeconds)
	{
		bTourShot = true;
		const FString Name = FString::Printf(TEXT("ui_%02d_%s.png"), TourStep + 1, *TourSteps[TourStep].Replace(TEXT(":"), TEXT("_")));
		FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Capturas"), Name), true, false);
	}
	if (Now < TourNextAt || TourStep + 1 >= TourSteps.Num())
	{
		return;
	}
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
	const UGalSimSubsystem* Sim = GetSim();
	const FGalSimSnapshotPtr Snapshot = Sim->GetSnapshot();
	if (Sim->IsLife())
	{
		if (Step == TEXT("rueda"))
		{
			Life->ToggleWheel();
		}
		else if (Step == TEXT("respuesta"))
		{
			Life->Answer(Id);
		}
		else if (Step == TEXT("elegir"))
		{
			GetSim()->SendCommand(FString::Printf(TEXT("elegir %d"), Id));
		}
		return;
	}
	if (Step == TEXT("persona"))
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
	else if (Step == TEXT("cerrar"))
	{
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
	Gestor->MarkAsked(FPlatformTime::Seconds());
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
	EGalSimSheet Kind = EGalSimSheet::Person;
	int32 Id = 0;
	const bool bHit = PickAt(Mouse, Kind, Id);
	if (bLeft)
	{
		const bool bDouble = bHit && Kind == EGalSimSheet::Person && Id == LastClickPerson && Now - LastClickAt <= DoubleClickSeconds &&
			(Mouse - LastClickAtPixel).Size() <= DoubleClickPixels;
		if (bDouble)
		{
			Follow(Id); // menus.md 4.2 says "llevarla" (U4); until then the camera follows her (demo-unreal.md 5.3)
			LastClickAt = -10.0;
			return;
		}
		LastClickAt = Now;
		LastClickAtPixel = Mouse;
		LastClickPerson = bHit && Kind == EGalSimSheet::Person ? Id : 0;
		if (bHit)
		{
			Select(Kind, Id);
		}
		else
		{
			Gestor->CloseSheet();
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
	if (Sim->IsLife())
	{
		if (Pressed(EKeys::Q))
		{
			Life->ToggleWheel();
		}
		if (Pressed(EKeys::F))
		{
			Life->Follow();
		}
		const FKey Answers[3] = {EKeys::One, EKeys::Two, EKeys::Three};
		for (int32 Index = 0; Index < 3; ++Index)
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
	// menus.md 12: C castro, J assembly, N zones, R chronicle; Esc closes the menu, the sheet and the panels.
	const struct
	{
		FKey Key;
		const TCHAR* Panel;
	} Panels[] = {{EKeys::C, TEXT("castro")}, {EKeys::J, TEXT("asamblea")}, {EKeys::N, TEXT("zonas")}, {EKeys::R, TEXT("cronica")}};
	for (const auto& Entry : Panels)
	{
		if (Pressed(Entry.Key))
		{
			Gestor->TogglePanel(FName(Entry.Panel));
		}
	}
	if (Pressed(EKeys::Escape))
	{
		if (Gestor->HasMenu())
		{
			Gestor->HideMenu();
		}
		else if (Gestor->HasSheet())
		{
			Gestor->CloseSheet();
		}
		else
		{
			Gestor->ClosePanels();
		}
	}
}
