#include "MageOutfit.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "MageVisuals.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

// With a name, because the ones inside are so short that other files have them too
namespace MageOutfitParts
{
	// In the order of UMageOutfit::Shapes
	enum EShape { Cube, Cylinder, Cone, Sphere };

	enum class EPlace
	{
		/** Follows its bone */
		Bone,
		/** The same, once on each side. The numbers are those of the left one */
		Pair,
		/** Follows the right hand, but always upright. Measured from the hand */
		Hand
	};

	/** The numbers are centimeters on the body in its reference pose: X is its left, Y is ahead and Z is up from the ground */
	struct FPart
	{
		EMageItemSlot Slot;
		EPlace Place;
		/** Without the side in the pairs */
		const TCHAR* Bone;
		EShape Shape;
		/** Centers of the base and of the top */
		FVector From;
		FVector To;
		float Width;
		float Depth;
		/** Without one it has the color of the rarity */
		TOptional<FLinearColor> Color;
	};

	const FLinearColor Wood(0.2f, 0.09f, 0.03f);
	const FLinearColor Leather(0.16f, 0.07f, 0.03f);
	const FLinearColor BlueCloth(0.05f, 0.09f, 0.4f);
	const FLinearColor RedCloth(0.25f, 0.03f, 0.06f);
	const FLinearColor Cover(0.14f, 0.04f, 0.3f);
	const FLinearColor Paper(0.75f, 0.65f, 0.42f);

	const FPart Figures[] = {
		// A stick with a gem
		{ EMageItemSlot::Staff, EPlace::Hand, TEXT("hand_r"), Cylinder, FVector(0, 0, -78), FVector(0, 0, 64), 4, 4, Wood },
		{ EMageItemSlot::Staff, EPlace::Hand, TEXT("hand_r"), Cylinder, FVector(0, 0, 54), FVector(0, 0, 60), 8, 8, Leather },
		{ EMageItemSlot::Staff, EPlace::Hand, TEXT("hand_r"), Cone, FVector(0, 0, 74), FVector(0, 0, 60), 17, 17, {} },
		{ EMageItemSlot::Staff, EPlace::Hand, TEXT("hand_r"), Cone, FVector(0, 0, 74), FVector(0, 0, 96), 17, 17, {} },

		// Open, floating next to the left shoulder
		{ EMageItemSlot::Grimoire, EPlace::Bone, TEXT("pelvis"), Cube, FVector(52, 18, 122), FVector(38, 18, 128), 3, 28, Cover },
		{ EMageItemSlot::Grimoire, EPlace::Bone, TEXT("pelvis"), Cube, FVector(52, 18, 122), FVector(66, 18, 128), 3, 28, Cover },
		{ EMageItemSlot::Grimoire, EPlace::Bone, TEXT("pelvis"), Cube, FVector(51, 18, 125), FVector(39, 18, 130), 3, 24, Paper },
		{ EMageItemSlot::Grimoire, EPlace::Bone, TEXT("pelvis"), Cube, FVector(53, 18, 125), FVector(65, 18, 130), 3, 24, Paper },
		{ EMageItemSlot::Grimoire, EPlace::Bone, TEXT("pelvis"), Cube, FVector(52, 18, 121), FVector(52, 18, 128), 4, 31, {} },

		{ EMageItemSlot::Hat, EPlace::Bone, TEXT("head"), Cylinder, FVector(0, 2, 174), FVector(0, 1.7, 176), 50, 50, BlueCloth },
		{ EMageItemSlot::Hat, EPlace::Bone, TEXT("head"), Cylinder, FVector(0, 1.7, 176), FVector(0, 1, 182), 26, 27, {} },
		{ EMageItemSlot::Hat, EPlace::Bone, TEXT("head"), Cone, FVector(0, 1, 180), FVector(0, -8, 218), 25, 26, BlueCloth },

		// The skirt is a cone whose tip is inside of the chest
		{ EMageItemSlot::Robe, EPlace::Bone, TEXT("pelvis"), Cone, FVector(0, 1, 42), FVector(0, 1, 152), 78, 80, RedCloth },
		{ EMageItemSlot::Robe, EPlace::Bone, TEXT("spine_03"), Cylinder, FVector(0, 2, 98), FVector(0, 1, 146), 40, 38, RedCloth },
		{ EMageItemSlot::Robe, EPlace::Bone, TEXT("spine_01"), Cylinder, FVector(0, 2, 98), FVector(0, 2, 104), 43, 42, {} },
		{ EMageItemSlot::Robe, EPlace::Bone, TEXT("spine_05"), Cone, FVector(0, -1, 139), FVector(0, -1, 164), 58, 48, {} },
		{ EMageItemSlot::Robe, EPlace::Pair, TEXT("upperarm"), Sphere, FVector(21, -2.6, 132), FVector(21, -2.6, 154), 22, 22, RedCloth },
		{ EMageItemSlot::Robe, EPlace::Pair, TEXT("upperarm"), Cylinder, FVector(19, -2.6, 143.6), FVector(37, -1.8, 118), 16, 16, RedCloth },
		{ EMageItemSlot::Robe, EPlace::Pair, TEXT("lowerarm"), Cone, FVector(46, 13, 107), FVector(28, -11, 130), 23, 23, RedCloth },
		// Legs of the same color, because the knees come out of the skirt when running
		{ EMageItemSlot::Robe, EPlace::Pair, TEXT("thigh"), Cylinder, FVector(10, 2.6, 92), FVector(12.3, 2.6, 50), 20, 21, RedCloth },
		{ EMageItemSlot::Robe, EPlace::Pair, TEXT("calf"), Sphere, FVector(12.3, 3, 40), FVector(12.3, 3, 62), 19, 20, RedCloth },
		{ EMageItemSlot::Robe, EPlace::Pair, TEXT("calf"), Cylinder, FVector(12.3, 2.4, 50), FVector(13, 1, 30), 15, 16, RedCloth },

		{ EMageItemSlot::Gloves, EPlace::Pair, TEXT("hand"), Sphere, FVector(47, 14.5, 106), FVector(55, 26, 93), 12, 12, Leather },
		{ EMageItemSlot::Gloves, EPlace::Pair, TEXT("hand"), Cylinder, FVector(45.5, 12.5, 107), FVector(49.3, 17.7, 102), 12, 12, {} },

		{ EMageItemSlot::Boots, EPlace::Pair, TEXT("calf"), Cylinder, FVector(14, -0.5, 7), FVector(13, 1.5, 34), 16, 17, Leather },
		{ EMageItemSlot::Boots, EPlace::Pair, TEXT("calf"), Cylinder, FVector(13.1, 1.3, 31), FVector(12.9, 1.7, 37), 19, 20, {} },
		{ EMageItemSlot::Boots, EPlace::Pair, TEXT("foot"), Sphere, FVector(15, 7, -1), FVector(15, 7, 13), 15, 35, Leather },
	};

	/** Shapes measure one meter and have their pivot in the center */
	FTransform GetTransform(const FPart& Part)
	{
		const FVector Axis = Part.To - Part.From;
		return FTransform(FQuat::FindBetweenVectors(FVector::UpVector, Axis), (Part.From + Part.To) * 0.5f,
			FVector(Part.Width, Part.Depth, Axis.Size()) / 100.0f);
	}

	/** The body is symmetrical in its reference pose */
	FVector Mirror(const FVector& Point) { return FVector(-Point.X, Point.Y, Point.Z); }

	FName GetTag(EMageItemSlot Slot) { return FName(MageItems::GetSlotName(Slot)); }
}

UMageOutfit::UMageOutfit()
{
	// In the order of EShape
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	Shapes = { CubeMesh.Object, CylinderMesh.Object, ConeMesh.Object, SphereMesh.Object };
	Material = ShapeMaterial.Object;

	Shown.SetNum(MageItems::SlotCount);
}

int32 UMageOutfit::CountParts(EMageItemSlot Slot) const
{
	using namespace MageOutfitParts;

	int32 Total = 0;
	for (const USceneComponent* Part : Parts)
	{
		Total += Part->IsA<UStaticMeshComponent>() && Part->ComponentHasTag(GetTag(Slot));
	}
	return Total;
}

void UMageOutfit::Show(USkeletalMeshComponent* Body, const TArray<FMageItem>& Equipment)
{
	using namespace MageOutfitParts;

	if (GetNetMode() == NM_DedicatedServer || !Body->GetSkeletalMeshAsset())
	{
		return;
	}

	for (int32 Index = 0; Index < Shown.Num() && Index < Equipment.Num(); ++Index)
	{
		const FMageItem& Item = Equipment[Index];
		if (Item == Shown[Index])
		{
			continue;
		}

		Shown[Index] = Item;
		const FName Tag = GetTag(static_cast<EMageItemSlot>(Index));
		for (int32 Part = Parts.Num() - 1; Part >= 0; --Part)
		{
			if (Parts[Part]->ComponentHasTag(Tag))
			{
				Parts[Part]->DestroyComponent();
				Parts.RemoveAt(Part);
			}
		}
		if (!Item.IsEmpty())
		{
			AddFigure(Body, Item);
		}
	}
}

void UMageOutfit::AddFigure(USkeletalMeshComponent* Body, const FMageItem& Item)
{
	using namespace MageOutfitParts;

	const FName Tag = GetTag(Item.Slot);
	auto AddPart = [&](const FPart& Part, USceneComponent* Parent, FName Bone, const FTransform& Transform)
	{
		UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(GetOwner());
		Mesh->SetStaticMesh(Shapes[Part.Shape]);
		Mesh->SetMaterial(0, Material);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->ComponentTags.Add(Tag);
		Mesh->SetupAttachment(Parent, Bone);
		Mesh->SetRelativeTransform(Transform);
		Mesh->RegisterComponent();
		MageVisuals::SetColor(Mesh, Part.Color.Get(MageItems::GetColor(Item.Rarity)));
		Parts.Add(Mesh);
	};
	auto AddToBone = [&](const FPart& Part, const FString& Bone)
	{
		const FTransform Reference(Body->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(FName(Bone)));
		AddPart(Part, Body, FName(Bone), GetTransform(Part).GetRelativeTransform(Reference));
	};

	USceneComponent* Hand = nullptr;
	for (const FPart& Part : Figures)
	{
		if (Part.Slot != Item.Slot)
		{
			continue;
		}

		switch (Part.Place)
		{
		case EPlace::Bone:
			AddToBone(Part, Part.Bone);
			break;

		case EPlace::Pair:
		{
			AddToBone(Part, FString(Part.Bone) + TEXT("_l"));
			FPart Right = Part;
			Right.From = Mirror(Part.From);
			Right.To = Mirror(Part.To);
			AddToBone(Right, FString(Part.Bone) + TEXT("_r"));
			break;
		}

		case EPlace::Hand:
			if (!Hand)
			{
				Hand = NewObject<USceneComponent>(GetOwner());
				Hand->ComponentTags.Add(Tag);
				Hand->SetupAttachment(Body, Part.Bone);
				// Inside of the fist
				Hand->SetRelativeLocation(FVector(-9.0f, 3.0f, 0.0f));
				Hand->SetUsingAbsoluteRotation(true);
				Hand->RegisterComponent();
				Parts.Add(Hand);
			}
			AddPart(Part, Hand, NAME_None, GetTransform(Part));
			break;
		}
	}
}
