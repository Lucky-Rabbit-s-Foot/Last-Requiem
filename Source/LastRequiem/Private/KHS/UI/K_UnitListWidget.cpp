// Fill out your copyright notice in the Description page of Project Settings.


#include "KHS/UI/K_UnitListWidget.h"

#include "BJM/Unit/B_UnitBase.h"
#include "Components/Spacer.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "KHS/Drone/K_Drone.h"
#include "KHS/Util/K_LoggingSystem.h"
#include "Kismet/GameplayStatics.h"

void UK_UnitListWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	//Drone 델리게이트 구독(MULTICAST)
	// AK_Drone* drone = Cast<AK_Drone>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0));
	// check(drone);
	// DetectionDelegateHandle = drone->onUnitDetected.AddUObject(
	// 		this, &UK_UnitListWidget::OnUnitDetected);
	// LostDetectionDelegateHandle = drone->onUnitLostDetection.AddUObject(
	// 	this, &UK_UnitListWidget::OnUnitLostDetection);
}

void UK_UnitListWidget::NativeDestruct()
{
	//Drone 델리게이트 구독해제
	// AK_Drone* drone = Cast<AK_Drone>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0));
	// check(drone);
	// if (DetectionDelegateHandle.IsValid())
	// {
	// 	drone->onUnitDetected.Remove(DetectionDelegateHandle);
	// }
	// 	
	// if (LostDetectionDelegateHandle.IsValid())
	// {
	// 	drone->onUnitLostDetection.Remove(LostDetectionDelegateHandle);
	// }
	
	//남아있는 유닛들에 대한 Death 델리게이트 구독해제
	for (auto& pair : unitSlotMap)
	{
		UK_UnitSlotWiddget* slot = pair.Value;
		if (!ensureMsgf(slot, TEXT("K_UnitListWidget : No UnitSlot")))
		{
			return;
		}
		slot->onSlotClickedDel.RemoveDynamic(this, &UK_UnitListWidget::OnUnitListClicked);
		
		AB_UnitBase* unit = Cast<AB_UnitBase>(pair.Key);
		if (!ensureMsgf(unit, TEXT("K_UnitListWidget : No Unit")))
		{
			return;
		}
		unit->OnUnitDieDelegate.RemoveDynamic(this, &UK_UnitListWidget::OnUnitDied);
		unit->OnUnitSpeakChanged.RemoveDynamic ( this , &UK_UnitListWidget::OnUnitSpeakChanged );
	}
	
	
	Super::NativeDestruct();
}

void UK_UnitListWidget::OnUnitDetected(AActor* detectedUnit)
{
	if (!ensureMsgf(detectedUnit, TEXT("UnitListWidget : There is no detectedUnit!")))
	{
		return;
	}
	
	AB_UnitBase* unit = Cast<AB_UnitBase>(detectedUnit);
	if (!unit)
	{
		KHS_TRACE("It is not AB_UnitBase Actor");
		return;
	}
	
	UK_UnitSlotWiddget* unitSlot = GetOrCreateUnitSlot(detectedUnit);
	if (!unitSlot)
	{
		KHS_TRACE("Fail to get or create unitslot for unit : %p", unitSlot);;
		return;
	}
	//State Update
	if (unitSlot->GetSlotState() != EUnitSlotState::DEAD)
	{
		unitSlot->SetSlotState(EUnitSlotState::DETECTED);
	}
		
	//Data Update
	FUnitProfileData data = unit->GetUnitProfileData();
		
	unitSlot->UpdateUnitData(data);
}

void UK_UnitListWidget::OnUnitLostDetection(AActor* lostUnit)
{
	if (!ensureMsgf(lostUnit, TEXT("UnitListWidget : There is no lostUnit!")))
	{
		return;
	}
	
	if (unitSlotMap.Contains(lostUnit))
	{
		UK_UnitSlotWiddget* unitSlot = unitSlotMap[lostUnit];
		if (!unitSlot)
		{
			KHS_TRACE("Fail to get unitslot from unitSlotMap : %p", unitSlot);;
			return;
		}
		//DEAD가 아니면 UNDETECTED로 변경
		if (unitSlot->GetSlotState() != EUnitSlotState::DEAD)
		{
			unitSlot->SetSlotState(EUnitSlotState::UNDETECTED);
		}
	}
}

void UK_UnitListWidget::OnUnitDied(AActor* deadUnit)
{
	if (!ensureMsgf(deadUnit, TEXT("UnitListWidget : There is no deadUnit!")))
	{
		return;
	}
	
	//유닛슬롯 맵핑에서 상태변경
	if (unitSlotMap.Contains(deadUnit))
	{
		UK_UnitSlotWiddget* unitSlot = unitSlotMap[deadUnit];
		if (!unitSlot)
		{
			KHS_WARN("UnitListWidget : There is no unitslot from unitSlotMap");
		}
		unitSlot->SetSlotState(EUnitSlotState::DEAD);
	}
	
	//구독해제
	AB_UnitBase* unit = Cast<AB_UnitBase>(deadUnit);
	if (!unit)
	{
		KHS_INFO("the deadUnit is not type of AB_UnitBase");
	}
	unit->OnUnitDieDelegate.RemoveDynamic(this, &UK_UnitListWidget::OnUnitDied);
}

void UK_UnitListWidget::OnUnitListClicked(AActor* selectedUnit)
{
	onUnitListSelectedDel.Broadcast(selectedUnit);
}

UK_UnitSlotWiddget* UK_UnitListWidget::GetOrCreateUnitSlot(AActor* unitActor)
{
	if (!unitActor)
	{
		KHS_WARN("unitActor is Null");
		return nullptr;
	}
	
	//이미 존재하면 반환
	if (unitSlotMap.Contains(unitActor))
	{
		return unitSlotMap[unitActor];
	}
	
	//없으면 새로 생성
	if (!unitSlotWidget)
	{
		KHS_ERROR("unitSlotWidget is NULL! Cannot create slot.");
        return nullptr;
	}
	
	UK_UnitSlotWiddget* newSlot = CreateWidget<UK_UnitSlotWiddget>(GetWorld(), unitSlotWidget);
	if (!ensureMsgf(newSlot, TEXT("UnitListWidget : There is no new slot!")))
	{
		return nullptr;
	}
	//생성되면 해당 유닛을 슬롯에 연결 후 UI클릭 이벤트 구독
	newSlot->SetLinkedUnit(unitActor);
	newSlot->onSlotClickedDel.AddDynamic(this, &UK_UnitListWidget::OnUnitListClicked);
		
	unitSlotMap.Add(unitActor, newSlot);
	AddUnitSlot(newSlot);
		
	//유닛별 Death Delegate 구독
	//AB_UnitBase* unit = Cast<AB_UnitBase>(unitActor);
	// if (!ensureMsgf(unit, TEXT("UnitListWidget : the unitActor is not type of AB_UnitBase!")))
	// {
	// 	return nullptr;
	// }
	// unit->OnUnitDieDelegate.AddDynamic(this, &UK_UnitListWidget::OnUnitDied);
	// unit->OnUnitSpeakChanged.AddDynamic ( this , &UK_UnitListWidget::OnUnitSpeakChanged );
	
	return newSlot;
}

void UK_UnitListWidget::AddUnitSlot(UK_UnitSlotWiddget* newSlot)
{
	if (!newSlot || !UnitSlotList)
	{
		KHS_WARN("newSlot and untSlotList is NULL");
		return;
	}
	
	UVerticalBoxSlot* childSlot = UnitSlotList->AddChildToVerticalBox(newSlot);
	if (!childSlot)
	{
		KHS_WARN("childSlot is NULL");
		return;
	}
	//childSlot->SetHorizontalAlignment ( EHorizontalAlignment::HAlign_Right );
	// (20251226) W : 에디터에서 슬롯 간격 조정하기 위해 추가
	childSlot->SetPadding ( FMargin ( 0.f , 0.f , 0.f , UnitSlotSpacing * 1.f ) );
}

void UK_UnitListWidget::BindToDroneEvents(FDelegateHandle detectionHandle, FDelegateHandle lostDetectionHandle)
{
	DetectionDelegateHandle = detectionHandle;
	LostDetectionDelegateHandle = lostDetectionHandle;
}

void UK_UnitListWidget::UnbindFromDroneEvents()
{
	DetectionDelegateHandle.Reset();
	LostDetectionDelegateHandle.Reset();
}

void UK_UnitListWidget::BindToUnitEvents(AActor* unitActor)
{
}

void UK_UnitListWidget::UnbindFromUnitEvents(AActor* unitActor)
{
}

void UK_UnitListWidget::UpdateDetectedUnitInfo(AActor* detectedUnit, const FUnitProfileData& profileData)
{
	if (!detectedUnit)
	{
		return;
	}

	UK_UnitSlotWiddget* unitSlot = GetOrCreateUnitSlot(detectedUnit);
	if (unitSlot)
	{
		if (unitSlot->GetSlotState() != EUnitSlotState::DEAD)
		{
			unitSlot->SetSlotState(EUnitSlotState::DETECTED);
		}

		unitSlot->UpdateUnitData(profileData);
	}
}

void UK_UnitListWidget::UpdateLostUnitInfo(AActor* lostUnit)
{
	if (!lostUnit)
	{
		return;
	}

	if (unitSlotMap.Contains(lostUnit))
	{
		UK_UnitSlotWiddget* unitSlot = unitSlotMap[lostUnit];
		if (unitSlot)
		{
			if (unitSlot->GetSlotState() != EUnitSlotState::DEAD)
			{
				unitSlot->SetSlotState(EUnitSlotState::UNDETECTED);
			}
		}
	}
}

void UK_UnitListWidget::OnUnitSpeakChanged ( AB_UnitBase* Unit , bool bIsSpeaking , FString StateText )
{
	if (!ensureMsgf(Unit, TEXT("Unit is NULL!")))
	{
		return;
	}

	if (unitSlotMap.Contains ( Unit ))
	{
		UK_UnitSlotWiddget* TargetSlot = unitSlotMap[Unit];
		if (!TargetSlot)
		{
			KHS_WARN("Cannot find TargetSlot in unitSlotMap!");
			return;
		}
		TargetSlot->SetSpeakingState ( bIsSpeaking , StateText );
	}
}
