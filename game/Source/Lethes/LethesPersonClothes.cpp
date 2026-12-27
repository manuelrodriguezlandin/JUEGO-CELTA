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
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

#include "LethesPlaces.h"

namespace LethesClothes
{
	// Natural wool from black brown to raw, the dyed wool of the women as it is worn at work, and the hair (sRGB; the
	// palette of tools/render/paleta.py and of the manifest of game/Fuentes/Ropa). Blue and green are not here.
	constexpr uint32 Wool[] = {0x2b2420, 0x4a3628, 0x6b4f37, 0x736e66, 0xb3a68c};
	constexpr uint32 Dyed[] = {0x7e4230, 0x977064, 0x6c3d28, 0x86784f};
	constexpr uint32 HairDark[] = {0x1c1511, 0x2e2018, 0x3a281c};
	constexpr uint32 HairLight = 0x6b4a2e;
	constexpr uint32 HairRed = 0x6e3520;
	constexpr uint32 HairGrey = 0x8a857c;
	constexpr uint32 Skin[] = {0xb98a68, 0xa87856, 0xc49a78};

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
	const bool bChild = AgeYears < 14;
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
	const auto Draw = [this](uint32 Salt) { return FLethesPlaces::Unit(FLethesPlaces::Mix(static_cast<uint32>(PersonId), 200 + Salt)); };
	const bool bChild = AgeYears < 14;
	FLinearColor UnderColour = FLinearColor::Black;
	float UnderHemCm = 0.0f;
	const bool bClothes = PutOnClothes(AgeYears, UnderColour, UnderHemCm);
	if (Base == nullptr)
	{
		return;
	}
	// Men: three in four in the three darkest; children, undyed and light; women, six in ten a worn dyed dress.
	const double Tone = Draw(1);
	FLinearColor Body = Of(bChild ? Wool[Tone < 0.5 ? 4 : 3] : Tone < 0.75 ? Wool[FMath::Min(static_cast<int32>(Tone / 0.25), 2)] : Wool[Tone < 0.9 ? 3 : 4]);
	if (!bChild && !bMale && Draw(2) < 0.6)
	{
		// The ochre, the least sure, half as often as the others. Worn: lighter and greyer.
		const double Dye = Draw(3) * 3.5;
		Body = FMath::Lerp(Of(Dyed[FMath::Min(static_cast<int32>(Dye), 3)]), Of(0xa39a8c), 0.3f);
	}
	const FLinearColor OverColour = bMale ? Of(Wool[Draw(4) < 0.6 ? 0 : 1]) : Of(Wool[1 + FMath::Min(static_cast<int32>(Draw(4) * 3.0), 2)]);
	const double Shade = Draw(5);
	FLinearColor Hair = Of(Shade < 0.85 ? HairDark[FMath::Min(static_cast<int32>(Shade / 0.2834), 2)] : Shade < 0.97 ? HairLight : HairRed);
	Hair = FMath::Lerp(Hair, Of(HairGrey), static_cast<float>(FMath::Clamp((AgeYears - 38.0) / 25.0, 0.0, 0.9)));
	for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
	{
		UMaterialInstanceDynamic* Paint = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(Slot));
		if (Paint == nullptr)
		{
			Paint = UMaterialInstanceDynamic::Create(Base, this);
			Mesh->SetMaterial(Slot, Paint);
		}
		Paint->SetVectorParameterValue(TEXT("Piel"), Of(Skin[FMath::Min(static_cast<int32>(Draw(6) * 3.0), 2)]));
		Paint->SetVectorParameterValue(TEXT("Pelo"), Hair);
		Paint->SetScalarParameterValue(TEXT("Talla"), MeshHeightCm / 180.0f);
		if (bClothes)
		{
			// Under the garments the body is painted the colour of the tunic (where the wool of a stride lets it through)
			// and bare below the hem; the cloak is a mesh, not paint.
			Paint->SetVectorParameterValue(TEXT("Lana"), UnderColour);
			Paint->SetVectorParameterValue(TEXT("LanaEncima"), UnderColour);
			Paint->SetScalarParameterValue(TEXT("Bajo"), UnderHemCm + 4.0f);
			Paint->SetScalarParameterValue(TEXT("Manto"), 0.0f);
		}
		else
		{
			Paint->SetVectorParameterValue(TEXT("Lana"), Body);
			Paint->SetVectorParameterValue(TEXT("LanaEncima"), OverColour);
			Paint->SetScalarParameterValue(TEXT("Bajo"), bMale || bChild ? 74.0f : 50.0f); // painted on the legs, a tunic any longer looks like breeches
			Paint->SetScalarParameterValue(TEXT("Manto"), bChild ? 0.0f : 1.0f);
		}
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
