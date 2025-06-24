// Fill out your copyright notice in the Description page of Project Settings.


#include "TestGameMode.h"
#include "TestPlayer.h"

ATestGameMode::ATestGameMode()
{
	// ATestPlayer를 기본 Pawn 클래스로 설정
	DefaultPawnClass = ATestPlayer::StaticClass();
}
