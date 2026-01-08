// Fill out your copyright notice in the Description page of Project Settings.


#include "KHS/UI/K_UnitSlotWiddget.h"

#include <string>

#include "BJM/Unit/B_UnitBase.h"
#include "KHS/Util/K_LoggingSystem.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Dataflow/DataflowMathNodes.h"
#include "KHS/UI/K_UIManagerSubsystem.h"

void UK_UnitSlotWiddget::NativeConstruct()
{
	Super::NativeConstruct();
	
	check(SlotButton);
	SlotButton->OnClicked.AddDynamic(this, &UK_UnitSlotWiddget::OnSlotClicked);
	
	SetSlotState(EUnitSlotState::DETECTED);
}

void UK_UnitSlotWiddget::NativeTick(const FGeometry& Geometry, float TimeDelta)
{
	Super::NativeTick(Geometry , TimeDelta);
	
	if (!CanUpdateUIData(TimeDelta))
	{
		return;
	}
}


bool UK_UnitSlotWiddget::CanUpdateUIData(float TimeDelta)
{
	if (currentState != EUnitSlotState::DETECTED)
	{
		bIsActive = false;
		return false;
	}
	
	//HP, SP bar 보간 (Active일때만 업데이트 작동)
    if (!bIsActive)
    {
     	KHS_INFO("the unit is not active");
    }
	
	currentDisplayedHP = FMath::FInterpTo(currentDisplayedHP, targetDisplayedHP, TimeDelta, UI_INTERP_SPEED);
	
	if (!ensureMsgf(HPBar, TEXT("HPBar binding is failed")))
	{
		return false;
	}
	float hpPercent = cachedUnitData.MaxHP > 0? currentDisplayedHP / cachedUnitData.MaxHP : 0.f;
	HPBar->SetPercent(hpPercent);
	
	currentDisplayedSP = FMath::FInterpTo(currentDisplayedSP, targetDisplayedSP, TimeDelta , UI_INTERP_SPEED );
	
	if (!ensureMsgf(SPBar, TEXT("SPBar binding is failed")))
	{
		return false;
	}
	float spPercent = cachedUnitData.MaxSanity > 0? currentDisplayedSP / cachedUnitData.MaxSanity : 0.f;
	SPBar->SetPercent(spPercent);
	
	
	return true;
}


void UK_UnitSlotWiddget::OnSlotClicked()
{
	if (!bIsActive)
	{
		KHS_INFO("the unit is not active");
		return;
	}
	
	//연결된 유닛이 있을때 클릭 델리게이트 브로드캐스트
	if (linkedUnit.IsValid())
	{
		onSlotClickedDel.Broadcast(linkedUnit.Get());
		
		// AB_UnitBase* unit = Cast<AB_UnitBase>(linkedUnit.Get());
		// if (unit && unit->IsAlive())
		// {
		// 	onSlotClickedDel.Broadcast(linkedUnit.Get());
		// }
	}
}

void UK_UnitSlotWiddget::UpdateUnitData(const FUnitProfileData& newData)
{
	cachedUnitData = newData;
	
	bIsActive = true;
	
	if (UnitName)
	{
		UnitName->SetText(newData.UnitName);
	}
	
	if (ProfileImage && newData.ProfileImage)
	{
		ProfileImage->SetBrushFromTexture(newData.ProfileImage);
	}
	
	//목표값은 Unit의 가장 최신 수치 반영
	targetDisplayedHP = newData.CurrentHP;
	targetDisplayedSP = newData.CurrentSanity;
	
	//첫 초기화 시에만 즉시 설정
	if (currentDisplayedHP == 0.0f)
	{
		currentDisplayedHP = targetDisplayedHP;
	}
	
	if (currentDisplayedSP == 0.0f)
	{
		currentDisplayedSP = targetDisplayedSP;
	}
	
	if (!newData.bIsAlive)
	{
		HPBar->SetPercent ( 0.0f );
		SetSlotState(EUnitSlotState::DEAD);
	}
}


void UK_UnitSlotWiddget::SetSlotState(EUnitSlotState newState)
{
	currentState = newState;
	
	// (20251229) W : Dead 상태가 되면 HPBar, SPBar 값 강제 0.0f으로 고정
	if (currentState == EUnitSlotState::DEAD)
	{
		targetDisplayedHP = 0.f;
		currentDisplayedHP = 0.f;

		if (HPBar)
		{
			HPBar->SetPercent ( 0.0f );
		}

		targetDisplayedSP = 0.f;
		currentDisplayedSP = 0.f;

		if (SPBar)
		{
			SPBar->SetPercent ( 0.0f );
		}
	}

	UpdateSlotVisualState();
}

void UK_UnitSlotWiddget::SetLinkedUnit(AActor* targetUnit)
{
	linkedUnit = targetUnit;
}

void UK_UnitSlotWiddget::SetSlotInteractable(bool bIsInteractable)
{
	if (SlotButton)
	{
		SlotButton->SetIsEnabled(bIsInteractable);
	}
}

void UK_UnitSlotWiddget::SetSpeakingState ( bool InIsSpeaking , FString StateText )
{
	bIsSpeaking = InIsSpeaking; 

	if (SpeechBubbleContainer)
	{
		if (InIsSpeaking)
		{
			SpeechBubbleContainer->SetVisibility ( ESlateVisibility::HitTestInvisible );
		}
		else
		{
			SpeechBubbleContainer->SetVisibility ( ESlateVisibility::Hidden );
		}
	}

	if (InIsSpeaking && MentalStateText)
	{
		MentalStateText->SetText ( FText::FromString ( StateText ) );
	}
}

void UK_UnitSlotWiddget::UpdateSlotVisualState()
{
	if (!BackgroundImg)
	{
		return;
	}
	
	//EUnitSlotState에 따라 배경이미지 색 변경 / DeatText 가시성 관리
	switch (currentState)
	{
		case EUnitSlotState::DETECTED:
		{
			SetSlotVisualState(FLinearColor(0.0f, 0.0f, 1.0f, 10.0f), ESlateVisibility::Hidden, true); // TEST : Default 0.5f
		}
		break;
	case EUnitSlotState::UNDETECTED:
		{
			SetSlotVisualState(FLinearColor(0.3f, 0.3f, 0.3f, 10.0f), ESlateVisibility::Hidden, true); // TEST : Default 0.5f
		}
		break;
	case EUnitSlotState::DEAD:
		{
			SetSlotVisualState(FLinearColor(0.5f, 0.0f, 0.0f, 0.5f), ESlateVisibility::Visible, false);
		}
		break;
		
	default:
		{
			SetSlotVisualState(FLinearColor(0.3f, 0.3f, 0.3f, 0.5f), ESlateVisibility::Hidden, false);
		}
		break;
	}
}

void UK_UnitSlotWiddget::SetSlotVisualState(FLinearColor color, ESlateVisibility visibility, bool bIsEnable)
{
	BackgroundImg->SetColorAndOpacity(color); 
	
	if (DeadText)
	{
		DeadText->SetVisibility(visibility);
	}
	
	if (SlotButton)
	{
		SlotButton->SetIsEnabled(bIsEnable);	
	}
}
