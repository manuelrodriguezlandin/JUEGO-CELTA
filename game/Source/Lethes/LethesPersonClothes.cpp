// The colours and the clothes of a person (docs/arte/biblia-visual.md 2.1 and 2.2; docs/arte/demo-arte.md point 5 and
// Iria's 2.11; docs/tareas-pc.md 3.37). See LethesPerson.h.
//
// The clothes are the studio's provisional garments (tools/render/ropa_maniqui.py -> game/Fuentes/Ropa ->
// tools/unreal/ropa_crear.py -> /Game/Castro/Ropa/SKM_Ropa_<piece>), skinned to the mannequin's skeleton and worn as
// followers of the body (SetLeaderPoseComponent): no animation of their own. Who wears what:
// - men from 14: the short tunic (Tunica_H) and the sayo pinned on the right shoulder (Sayo_H);
// - women from 14: the long dress (Vestido_M) and the mantle (Manto_M);
// - children: the undyed tunic with a cord, to the knee for boys (Tunica_Nino) and to mid-calf for girls (Tunica_Nina).
// Colours (Strabo III 3, 7 and the bible's table): the men in natural dark wool (the sayo six in ten nearly black); the
// women most in a worn plant dye (teja, rose, red-brown and, half as often, ochre); the children undyed. About half the
// women wear a pattern, and the pattern is their house's (the women of a house weave alike, [RECONSTRUCCION]):
// bands, checks or a border at the hem, in a second colour. No blue, no white, no linen, no gold (Iria 2.11).
// Without the garments imported (cabanas.ps1 -Solo Ropa), the mannequin is painted as before (M_Lethes_Gente).
#include "LethesPerson.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

#include "LethesPlaces.h"

namespace LethesClothes
{
	// Natural wool from black brown to raw, the dyed wool of the women as it is worn at work, and the hair (sRGB; the
	// palette of tools/render/paleta.py and of the manifest of game/Fuentes/Ropa). Blue and green are not here.
	constexpr uint32 Wool[] = {0x2b2420, 0x4a3628, 0x6b4f37, 0x7a6b55, 0xb3a68c}; // the grey-brown, warmer than the palette (736e66): under the sky of the game it read as blue
	constexpr uint32 Dyed[] = {0x7e4230, 0x977064, 0x6c3d28, 0x957040};
	constexpr uint32 HairDark[] = {0x1c1511, 0x2e2018, 0x3a281c};
	constexpr uint32 HairLight = 0x6b4a2e;
	constexpr uint32 HairRed = 0x6e3520;
	constexpr uint32 HairGrey = 0x8a857c;
	// The slots of the hair (SLOTS of tools/unreal/pelo_crear.py).
	enum ESlot : int32
	{
		HairCap,
		Braid,
		Tail,
		Band,
		Beard,
		Count,
	};
	// In the sun and the wind all the year: taken darker in Dress, the grown more than the children.
	constexpr uint32 Skin[] = {0xb98a68, 0xa87856, 0xc49a78};
	// Brown eyes above all, then hazel, grey and blue (the studio's shares, with no source).
	constexpr uint32 Eyes[] = {0x3a2416, 0x4c3220, 0x66553a, 0x6b7478, 0x5f7f93};
	constexpr double EyeShares[] = {0.38, 0.68, 0.82, 0.92, 1.0};
	constexpr int32 AdultAge = 14;
	constexpr int32 BeardAge = 19;

	// The garments by who wears them (the names of game/Fuentes/Ropa/manifiesto.json, checked by validar_unreal.py).
	const TCHAR* const ManUnder = TEXT("Tunica_H");
	const TCHAR* const ManOver = TEXT("Sayo_H");
	const TCHAR* const WomanUnder = TEXT("Vestido_M");
	const TCHAR* const WomanOver = TEXT("Manto_M");
	const TCHAR* const Boy = TEXT("Tunica_Nino");
	const TCHAR* const Girl = TEXT("Tunica_Nina");

	const FName SlotWool(TEXT("Lana"));
	const FName SlotSash(TEXT("Faja"));

	FLinearColor Of(uint32 Rgb)
	{
		return FLinearColor(FColor(static_cast<uint8>(Rgb >> 16), static_cast<uint8>((Rgb >> 8) & 0xFF), static_cast<uint8>(Rgb & 0xFF)));
	}

	USkeletalMesh* Piece(const TCHAR* Name)
	{
		const FString Path = FString::Printf(TEXT("/Game/Castro/Ropa/SKM_Ropa_%s.SKM_Ropa_%s"), Name, Name);
		return LoadObject<USkeletalMesh>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	// The hem of a garment at rest, in cm of the mannequin: the lowest point of its bounds (for the border at the hem
	// and for the paint of the body below it).
	float HemCm(const USkeletalMesh* Asset)
	{
		// PC: comprobar firma (USkeletalMesh::GetBounds, the imported bounds of the mesh).
		const FBoxSphereBounds Bounds = Asset->GetBounds();
		return static_cast<float>(Bounds.Origin.Z - Bounds.BoxExtent.Z);
	}

	struct FCloth
	{
		FLinearColor Wool = FLinearColor::Black;
		FLinearColor Second = FLinearColor::Black;
		float Pattern = 0.0f; // 0 plain, 1 bands, 2 checks, 3 a border at the hem
		FLinearColor Sash = FLinearColor::Black;
	};

	// One garment on a follower of the body: the mesh, and every slot a dynamic instance (the fade reaches them all).
	void Wear(USkeletalMeshComponent* Part, USkeletalMesh* Asset, USkeletalMeshComponent* Body, UObject* Holder, const FCloth& Cloth,
		float Worn)
	{
		if (Part == nullptr)
		{
			return;
		}
		if (Asset == nullptr)
		{
			Part->SetVisibility(false);
			return;
		}
		// PC: comprobar firma (SetSkeletalMeshAsset since UE 5.1; SetLeaderPoseComponent since UE 5.1, before SetMasterPoseComponent).
		if (Part->GetSkeletalMeshAsset() != Asset)
		{
			Part->EmptyOverrideMaterials(); // those of the garment before, when a child grows up
		}
		Part->SetSkeletalMeshAsset(Asset);
		Part->SetLeaderPoseComponent(Body);
		Part->SetVisibility(true);
		const float Hem = HemCm(Asset);
		const TArray<FName> Slots = Part->GetMaterialSlotNames();
		for (int32 Slot = 0; Slot < Part->GetNumMaterials(); ++Slot)
		{
			UMaterialInterface* Material = Part->GetMaterial(Slot);
			UMaterialInstanceDynamic* Paint = Cast<UMaterialInstanceDynamic>(Material);
			if (Paint == nullptr && Material != nullptr)
			{
				Paint = UMaterialInstanceDynamic::Create(Material, Holder);
				Part->SetMaterial(Slot, Paint);
			}
			if (Paint == nullptr)
			{
				continue;
			}
			const FName Name = Slots.IsValidIndex(Slot) ? Slots[Slot] : NAME_None;
			if (Name == SlotWool)
			{
				Paint->SetVectorParameterValue(TEXT("Lana"), Cloth.Wool);
				Paint->SetVectorParameterValue(TEXT("Lana2"), Cloth.Second);
				Paint->SetScalarParameterValue(TEXT("Dibujo"), Cloth.Pattern);
				Paint->SetScalarParameterValue(TEXT("Bajo"), Hem);
				Paint->SetScalarParameterValue(TEXT("Gastado"), Worn);
			}
			else if (Name == SlotSash)
			{
				Paint->SetVectorParameterValue(TEXT("Lana"), Cloth.Sash);
				Paint->SetVectorParameterValue(TEXT("Lana2"), Cloth.Sash);
			}
		}
	}
}

bool ALethesPerson::PutOnClothes(int32 AgeYears, FLinearColor& OutUnder, float& OutHemCm)
{
	using namespace LethesClothes;
	const bool bChild = AgeYears < AdultAge;
	USkeletalMesh* UnderAsset = Piece(bChild ? (bMale ? Boy : Girl) : (bMale ? ManUnder : WomanUnder));
	USkeletalMesh* OverAsset = bChild ? nullptr : Piece(bMale ? ManOver : WomanOver);
	if (UnderAsset == nullptr)
	{
		if (Under != nullptr)
		{
			Under->SetVisibility(false);
		}
		if (Over != nullptr)
		{
			Over->SetVisibility(false);
		}
		return false;
	}
	const auto Draw = [this](uint32 Salt) { return FLethesPlaces::Unit(FLethesPlaces::Mix(static_cast<uint32>(PersonId), 300 + Salt)); };
	const auto HouseDraw = [this](uint32 Salt) { return FLethesPlaces::Unit(FLethesPlaces::Mix(static_cast<uint32>(Household), 340 + Salt)); };
	FCloth Tunic;
	FCloth Cloak;
	if (bChild)
	{
		// Undyed: raw or grey-brown; a natural cord.
		Tunic.Wool = Of(Draw(1) < 0.5 ? Wool[4] : Wool[3]);
		Tunic.Sash = Of(Wool[2]);
	}
	else if (bMale)
	{
		// The tunic in any natural wool but the raw; the sayo dark: six in ten nearly black, three dark brown, one grey.
		Tunic.Wool = Of(Wool[FMath::Min(static_cast<int32>(Draw(1) * 4.0), 3)]);
		const double Dark = Draw(2);
		Cloak.Wool = Of(Dark < 0.6 ? Wool[0] : Dark < 0.9 ? Wool[1] : Wool[3]);
	}
	else
	{
		// Seven in ten a worn dye (the ochre, the least sure, half as often), the rest natural brown or grey.
		const double Dye = Draw(1);
		const uint32 Base = Dye < 0.7 ? Dyed[FMath::Min(static_cast<int32>(Draw(3) * 3.5), 3)] : Wool[Dye < 0.85 ? 2 : 3];
		Tunic.Wool = FMath::Lerp(Of(Base), Of(0xa39a8c), 0.15f);
		// Her house's weave, worn by about half its women: bands, checks or a border at the hem, in a second colour.
		if (Draw(4) < 0.5)
		{
			Tunic.Pattern = static_cast<float>(1 + FMath::Min(static_cast<int32>(HouseDraw(1) * 3.0), 2));
			const uint32 Other = Base == Wool[2] || Base == Wool[3] ? Dyed[FMath::Min(static_cast<int32>(HouseDraw(2) * 3.0), 2)]
				: Draw(5) < 0.5 ? Wool[1] : Dyed[3];
			Tunic.Second = FMath::Lerp(Of(Other), Of(0xa39a8c), 0.15f);
		}
		else
		{
			Tunic.Second = Tunic.Wool;
		}
		Tunic.Sash = Of(Draw(6) < 0.5 ? Dyed[0] : Wool[1]);
		// The mantle in natural wool, from dark to grey.
		Cloak.Wool = Of(Wool[FMath::Min(static_cast<int32>(Draw(2) * 4.0), 3)]);
	}
	if (Tunic.Pattern == 0.0f)
	{
		Tunic.Second = Tunic.Wool;
	}
	Cloak.Second = Cloak.Wool;
	// Worn and faded: more with the years (an old garment is paler than a new one).
	const float Worn = static_cast<float>(FMath::Clamp(0.15 + 0.2 * Draw(7) + 0.004 * AgeYears, 0.1, 0.5));
	Wear(Under, UnderAsset, Mesh, this, Tunic, Worn);
	Wear(Over, OverAsset, Mesh, this, Cloak, Worn);
	OutUnder = Tunic.Wool;
	OutHemCm = HemCm(UnderAsset);
	return true;
}

void ALethesPerson::Dress(int32 AgeYears)
{
	using namespace LethesClothes;
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Castro/Gente/M_Lethes_Gente.M_Lethes_Gente"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Base == nullptr)
	{
		return;
	}
	const auto Draw = [this](uint32 Salt) { return FLethesPlaces::Unit(FLethesPlaces::Mix(static_cast<uint32>(PersonId), 200 + Salt)); };
	const bool bChild = AgeYears < LethesClothes::AdultAge;
	FLinearColor UnderColour = FLinearColor::Black;
	float UnderHemCm = 0.0f;
	bGarments = PutOnClothes(AgeYears, UnderColour, UnderHemCm);
	// Men: three in four in the three darkest; children, undyed and light; women, seven in ten a worn dyed dress.
	const double Tone = Draw(1);
	FLinearColor Body = Of(bChild ? Wool[Tone < 0.5 ? 4 : 3] : Tone < 0.75 ? Wool[FMath::Min(static_cast<int32>(Tone / 0.25), 2)] : Wool[Tone < 0.9 ? 3 : 4]);
	if (!bChild && !bMale && Draw(2) < 0.7)
	{
		// The ochre, the least sure, half as often as the others. Worn: lighter and greyer.
		const double Dye = Draw(3) * 3.5;
		Body = FMath::Lerp(Of(Dyed[FMath::Min(static_cast<int32>(Dye), 3)]), Of(0xa39a8c), 0.3f);
	}
	const FLinearColor OverColour = bMale ? Of(Wool[Draw(4) < 0.6 ? 0 : 1]) : Of(Wool[1 + FMath::Min(static_cast<int32>(Draw(4) * 3.0), 2)]);
	const double Shade = Draw(5);
	FLinearColor Hair = Of(Shade < 0.85 ? HairDark[FMath::Min(static_cast<int32>(Shade / 0.2834), 2)] : Shade < 0.97 ? HairLight : HairRed);
	Hair = FMath::Lerp(Hair, Of(HairGrey), static_cast<float>(FMath::Clamp((AgeYears - 33.0) / 28.0, 0.0, 0.9)));
	// The face: every feature somewhere between two ends, always the same one for the same person; the children, larger
	// eyes, thin brows and a small nose; the lines, from some thirty years (outdoors they come early).
	const auto Between = [&Draw](uint32 Salt, double From, double To) { return static_cast<float>(FMath::Lerp(From, To, Draw(Salt))); };
	const float Grown = FMath::Clamp(static_cast<float>(AgeYears) / 18.0f, 0.0f, 1.0f);
	const FLinearColor EyeShape(Between(12, 0.93, 1.09), Between(13, 0.90, 1.08) * FMath::Lerp(1.18f, 1.0f, Grown), Between(14, 0.74, 1.12));
	const FLinearColor BrowShape((bMale ? Between(15, 1.0, 1.65) : Between(15, 0.65, 1.1)) * FMath::Lerp(0.6f, 1.0f, Grown), Between(16, -0.45, 0.45), Between(17, 0.02, 0.13));
	const FLinearColor MouthShape(Between(18, 0.82, 1.16) * FMath::Lerp(0.82f, 1.0f, Grown), Between(19, -0.35, 0.35), Between(20, 0.65, 1.25));
	const FLinearColor NoseShape(Between(21, 0.75, 1.35) * FMath::Lerp(0.75f, 1.0f, Grown), Between(22, -0.4, 0.5) - 0.5f * (1.0f - Grown), Between(23, 0.4, 1.5));
	bBeard = bMale && AgeYears >= BeardAge && Draw(11) < 0.65;
	// Without a beard: until 24 a thin one that comes in patches; later, badly shaved, some places longer (Iria, demo-arte.md
	// 3.1). Never a moustache on shaved cheeks, that is of the Gauls.
	const bool bDown = AgeYears < 25;
	const FLinearColor Shaved(bMale && AgeYears >= 17 && !bBeard ? (bDown ? Between(24, 0.45, 0.85) : Between(24, 0.2, 0.5)) : 0.0f, bBeard ? 1.0f : 0.0f, bDown ? 1.0f : 0.0f);
	const float Lines = static_cast<float>(FMath::Clamp((AgeYears - 26.0) / 34.0, 0.0, 1.0));
	int32 EyeColour = 0;
	for (const double Sort = Draw(26); EyeColour + 1 < static_cast<int32>(UE_ARRAY_COUNT(Eyes)) && Sort >= EyeShares[EyeColour];)
	{
		++EyeColour;
	}
	for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
	{
		UMaterialInstanceDynamic* Paint = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(Slot));
		if (Paint == nullptr)
		{
			Paint = UMaterialInstanceDynamic::Create(Base, this);
			Mesh->SetMaterial(Slot, Paint);
		}
		Paint->SetVectorParameterValue(TEXT("Piel"), Of(Skin[FMath::Min(static_cast<int32>(Draw(6) * 3.0), 2)]) * (bChild ? 0.82f : 0.70f));
		Paint->SetVectorParameterValue(TEXT("Pelo"), Hair);
		Paint->SetVectorParameterValue(TEXT("Ojos"), EyeShape);
		Paint->SetVectorParameterValue(TEXT("Cejas"), BrowShape);
		Paint->SetVectorParameterValue(TEXT("Boca"), MouthShape);
		Paint->SetVectorParameterValue(TEXT("Nariz"), NoseShape);
		Paint->SetVectorParameterValue(TEXT("Barba"), Shaved);
		Paint->SetVectorParameterValue(TEXT("Iris3"), Of(Eyes[EyeColour]));
		Paint->SetScalarParameterValue(TEXT("Vejez"), Lines);
		Paint->SetScalarParameterValue(TEXT("Calzado"), bShod ? 1.0f : 0.0f);
		// Under the garments the body is painted the colour of the tunic (where the wool of a stride lets it through) and
		// bare below the hem; the cloak is a mesh, not paint.
		Paint->SetVectorParameterValue(TEXT("Lana"), bGarments ? UnderColour : Body);
		Paint->SetVectorParameterValue(TEXT("LanaEncima"), bGarments ? UnderColour : OverColour);
		Paint->SetScalarParameterValue(TEXT("Bajo"), bGarments ? UnderHemCm + 4.0f : bMale || bChild ? 74.0f : 50.0f); // painted on the legs, a tunic any longer looks like breeches
		Paint->SetScalarParameterValue(TEXT("Manto"), bChild || bGarments ? 0.0f : 1.0f);
		Paint->SetScalarParameterValue(TEXT("Talla"), MeshHeightCm / 180.0f);
	}
	PutOn(AgeYears, Hair);
}

void ALethesPerson::PutOn(int32 AgeYears, const FLinearColor& Hair)
{
	const bool bChild = AgeYears < LethesClothes::AdultAge;
	const TCHAR* const Kind = bMale ? TEXT("Hombre") : bChild ? TEXT("Nina") : TEXT("Mujer");
	USkeletalMesh* Cut = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Castro/Pelo/SK_Pelo_%s.SK_Pelo_%s"), Kind, Kind), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Cut == nullptr)
	{
		return; // only the painted mannequin
	}
	if (Hairdo == nullptr)
	{
		Hairdo = NewObject<USkeletalMeshComponent>(this, TEXT("Hairdo"));
		Hairdo->SetupAttachment(Mesh);
		Hairdo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Hairdo->SetCanEverAffectNavigation(false);
		Hairdo->bReceivesDecals = false;
		Hairdo->RegisterComponent();
	}
	if (Hairdo->GetSkeletalMeshAsset() != Cut)
	{
		Hairdo->SetSkeletalMeshAsset(Cut);
		Hairdo->SetLeaderPoseComponent(Mesh, true);
		for (int32 Slot = 0; Slot < Hairdo->GetNumMaterials(); ++Slot)
		{
			Hairdo->SetMaterial(Slot, UMaterialInstanceDynamic::Create(Cut->GetMaterials()[Slot].MaterialInterface, this));
		}
	}
	const auto Draw = [this](uint32 Salt) { return FLethesPlaces::Unit(FLethesPlaces::Mix(static_cast<uint32>(PersonId), 200 + Salt)); };
	// The band is of wool, raw, brown or dyed, never of leather (Iria, demo-arte.md 3.1).
	const uint32 BandWools[] = {LethesClothes::Wool[4], LethesClothes::Wool[2], LethesClothes::Dyed[0], LethesClothes::Dyed[3]};
	const FLinearColor BandWool = LethesClothes::Of(BandWools[FMath::Min(static_cast<int32>(Draw(29) * 4.0), 3)]);
	for (int32 Slot = 0; Slot < FMath::Min<int32>(Hairdo->GetNumMaterials(), LethesClothes::Count); ++Slot)
	{
		if (UMaterialInstanceDynamic* Paint = Cast<UMaterialInstanceDynamic>(Hairdo->GetMaterial(Slot)))
		{
			Paint->SetVectorParameterValue(TEXT("Color"), Slot == LethesClothes::Band ? BandWool : Hair);
			Paint->SetScalarParameterValue(TEXT("Trama"), Slot == LethesClothes::Band ? 1.0f : 0.0f);
			Paint->SetScalarParameterValue(TEXT("Hebra"), Slot == LethesClothes::Band ? 0.0f : 1.0f);
		}
	}
	bCloak = !bChild;
	bTail = Draw(9) < 0.4;
	// A third of the grown, and more of the young men: "they tie their hair on the brow before the fight" (Strabo III 3, 7).
	bBand = !bChild && Draw(10) < (bMale && AgeYears < 35 ? 0.55 : 0.27);
	// Few things of metal, and cared for: about half the men and one woman in four carry a knife, sooner with the years
	// (those who lead a house, the old women who heal): [RECONSTRUCCION] of Iria (demo-arte.md 3.3). Never the dagger, one
	// in the castro and for the feast.
	const double Years = FMath::Clamp((AgeYears - 14.0) / 36.0, 0.0, 1.0);
	bKnife = !bChild && Draw(27) < (bMale ? FMath::Lerp(0.3, 0.75, Years) : FMath::Lerp(0.1, 0.45, Years));
	ShowPieces();
}

namespace LethesBelt
{
	// The skin of the belt at 140 degrees (her right, forward), in the mannequin at rest: "ropa: ..., cinto a 140 grados"
	// in the log of tools/unreal/ropa_crear.py.
	const FVector OnMan(-16.5, 15.7, 103.3);
	const FVector OnWoman(-16.5, 13.9, 101.0);
	const FName Bone(TEXT("spine_01"));
	// The loop of the sheath (its socket Cinto, here 2.4 cm higher: only the handle stands over the belt) and where the knife
	// goes in (its socket Cuchillo); it hangs a little forward.
	const FVector Loop(0.2, 1.29, 1.0);
	constexpr double LeanDegrees = 12.0;
	// Dark leather, and a worn handle of wood or antler (Iria, demo-arte.md 3.3): in the sun the plain ones looked like a stake.
	const FLinearColor Hide(0.050f, 0.027f, 0.014f);
	const FLinearColor Handle(0.085f, 0.050f, 0.026f);
	const FVector Mouth(0.0, 0.0, 4.0);
}

void ALethesPerson::WearKnife()
{
	const USkeletalMesh* Body = Mesh->GetSkeletalMeshAsset();
	if (bKnife && Sheath == nullptr && Body != nullptr && Body->GetRefSkeleton().FindBoneIndex(LethesBelt::Bone) != INDEX_NONE)
	{
		const auto Make = [this](const TCHAR* Name, USceneComponent* Parent) -> UStaticMeshComponent*
		{
			UStaticMesh* Shape = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Castro/Herramientas/%s.%s"), Name, Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (Shape == nullptr)
			{
				return nullptr;
			}
			UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(this, FName(Name));
			Piece->SetStaticMesh(Shape);
			Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Piece->SetCanEverAffectNavigation(false);
			Piece->bReceivesDecals = false;
			Piece->SetupAttachment(Parent, Parent == Mesh ? LethesBelt::Bone : NAME_None);
			Piece->RegisterComponent();
			for (const TPair<FName, FLinearColor>& Look : {TPair<FName, FLinearColor>(TEXT("cuero"), LethesBelt::Hide), TPair<FName, FLinearColor>(TEXT("madera_mango"), LethesBelt::Handle)})
			{
				const int32 Slot = Piece->GetMaterialIndex(Look.Key);
				UMaterialInstanceDynamic* Paint = Slot != INDEX_NONE ? Piece->CreateDynamicMaterialInstance(Slot) : nullptr;
				if (Paint != nullptr)
				{
					Paint->SetVectorParameterValue(TEXT("Color"), Look.Value);
				}
			}
			return Piece;
		};
		Sheath = Make(TEXT("SM_Herr_Cuchillo_Vaina"), Mesh);
		Knife = Sheath != nullptr ? Make(TEXT("SM_Herr_Cuchillo"), Sheath) : nullptr;
		if (Knife != nullptr)
		{
			Knife->SetRelativeTransform(FTransform(FRotator(0.0, 0.0, 180.0), LethesBelt::Mouth));
		}
	}
	if (Sheath != nullptr && Body != nullptr)
	{
		// Its back (+Y) to the body, hanging down; its own size whatever the size of who wears it.
		const FVector At = bMale ? LethesBelt::OnMan : LethesBelt::OnWoman;
		const FVector Out = FVector(At.X, At.Y, 0.0).GetSafeNormal();
		const FQuat Lean(Out, FMath::DegreesToRadians(LethesBelt::LeanDegrees));
		const FQuat Turn = Lean * FRotationMatrix::MakeFromZY(FVector::UpVector, -Out).ToQuat();
		const FTransform Hung(Turn, At - Turn.RotateVector(LethesBelt::Loop) / Scale, FVector(1.0 / Scale));
		const FTransform Rest(Body->GetComposedRefPoseMatrix(LethesBelt::Bone));
		Sheath->SetRelativeTransform(Hung.GetRelativeTransform(Rest));
		Sheath->SetVisibility(bKnife, true);
	}
}

void ALethesPerson::ShowPieces()
{
	// Off for the basket on the back, and before her own eyes, where it would be a wall.
	const bool bShow = bCloak && bCloakWanted && ToolName != TEXT("SM_Cesto_Espalda") && !Mesh->IsBoneHiddenByName(TEXT("head"));
	if (Over != nullptr)
	{
		Over->SetVisibility(bGarments && bShow && Over->GetSkeletalMeshAsset() != nullptr);
	}
	if (Hairdo == nullptr || Hairdo->GetSkeletalMeshAsset() == nullptr)
	{
		return;
	}
	const TPair<int32, bool> Pieces[] = {{LethesClothes::Braid, !bTail}, {LethesClothes::Tail, bTail},
		{LethesClothes::Band, bBand}, {LethesClothes::Beard, bBeard}};
	for (int32 Lod = 0; Lod < Hairdo->GetNumLODs(); ++Lod)
	{
		for (const TPair<int32, bool>& Piece : Pieces)
		{
			Hairdo->ShowMaterialSection(Piece.Key, Piece.Key, Piece.Value, Lod);
		}
	}
}

void ALethesPerson::SetCloak(bool bWanted)
{
	if (bWanted != bCloakWanted)
	{
		bCloakWanted = bWanted;
		ShowPieces();
	}
}

void ALethesPerson::SetShod(double Share)
{
	const bool bNow = FLethesPlaces::Unit(FLethesPlaces::Mix(static_cast<uint32>(PersonId), 228)) < Share;
	if (bNow != bShod)
	{
		bShod = bNow;
		Mesh->SetScalarParameterValueOnMaterials(TEXT("Calzado"), bShod ? 1.0f : 0.0f);
	}
}

void ALethesPerson::SetHousehold(int32 InHousehold)
{
	if (InHousehold == Household)
	{
		return;
	}
	Household = InHousehold;
	if (DressedAge >= 0)
	{
		Dress(DressedAge);
	}
}
