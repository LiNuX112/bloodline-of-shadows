// Fill out your copyright notice in the Description page of Project Settings.


#include "Bos/BossAIController.h"
#include "BehaviorTree/BehaviorTree.h" // Tambahkan include ini
#include "BehaviorTree/BlackboardData.h" // Tambahkan include ini
#include "BehaviorTree/BlackboardComponent.h"

ABossAIController::ABossAIController()
{
	// Anda bisa set default asset di konstruktor, tapi lebih sering dilakukan di Blueprint.
	// BehaviorTreeAsset = FindObject<UBehaviorTree>(nullptr, TEXT("/Game/AI/BT_BossBase.BT_BossBase"));
	// BlackboardDataAsset = FindObject<UBlackboardData>(nullptr, TEXT("/Game/AI/BB_BossBase.BB_BossBase"));
}

//void ABossAIController::BeginPlay()
//{
//	Super::BeginPlay();
//
//	//if (BlackboardDataAsset)
//	//{
//	//	// === PERBAIKAN FINAL DAN UNIVERSAL UNTUK MASALAH BLACKBOARD INI ===
//	//	// Gunakan GetBlackboardComponent() untuk mendapatkan pointer ke Blackboard Component internal AAIController.
//	//	// Jika belum ada, ia akan dibuat dan diinisialisasi dengan BlackboardDataAsset.
//	//	UBlackboardComponent* MyBlackboardComponent = GetBlackboardComponent();
//
//	//	// Periksa apakah inisialisasi berhasil.
//	//	// InitializeBlackboard() adalah metode yang menginisialisasi Blackboard internal.
//	//	// Ini adalah cara yang paling pasti untuk memastikan Blackboard siap.
//	//	// Perhatikan bahwa parameter untuk InitializeBlackboard di sini adalah const UBlackboardData&,
//	//	// yang lebih umum di versi UE5.
//	//	bool bBlackboardInitialized = false;
//	//	if (MyBlackboardComponent) // Jika komponen Blackboard sudah ada (dari default AAIController)
//	//	{
//	//		// Coba inisialisasi Blackboard Component yang sudah ada
//	//		bBlackboardInitialized = MyBlackboardComponent->InitializeBlackboard(*BlackboardDataAsset);
//	//	}
//	//	else // Jika belum ada, AAIController akan membuatnya saat RunBehaviorTree
//	//	{
//	//		// Ini adalah fallback: Blackboard akan diinisialisasi saat RunBehaviorTree pertama kali dipanggil
//	//		// jika belum diinisialisasi secara eksplisit di sini.
//	//		// Jadi, kita hanya mengandalkan RunBehaviorTree untuk menginisialisasi Blackboard.
//	//		bBlackboardInitialized = true; // Kita asumsikan berhasil karena RunBehaviorTree akan mengurusnya
//	//		UE_LOG(LogTemp, Warning, TEXT("Boss AI: Blackboard Component not found, will be initialized by Behavior Tree."));
//	//	}
//	//	// ===================================================================
//
//	//	if (bBlackboardInitialized)
//	//	{
//	//		UE_LOG(LogTemp, Warning, TEXT("Boss AI: Blackboard initialized."));
//	//	}
//	//	else
//	//	{
//	//		UE_LOG(LogTemp, Error, TEXT("Boss AI: Failed to initialize Blackboard."));
//	//	}
//	//}
//	//else
//	//{
//	//	UE_LOG(LogTemp, Error, TEXT("Boss AI: Blackboard Data Asset is NULL. Cannot initialize Blackboard."));
//	//}
//
//	//if (BehaviorTreeAsset)
//	//{
//	//	// RunBehaviorTree akan otomatis menginisialisasi Blackboard jika belum dilakukan
//	//	// menggunakan BlackboardDataAsset yang disetel di properti AIController.
//	//	RunBehaviorTree(BehaviorTreeAsset);
//	//	UE_LOG(LogTemp, Warning, TEXT("Boss AI: Behavior Tree started."));
//	//}
//	//else
//	//{
//	//	UE_LOG(LogTemp, Error, TEXT("Boss AI: Behavior Tree Asset is NULL. Cannot start Behavior Tree."));
//	//}
//}

void ABossAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// 1. Cek Validitas Asset
	if (BehaviorTreeAsset == nullptr || BlackboardDataAsset == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("Boss AI: BehaviorTree or Blackboard Data is MISSING in BP!"));
		return;
	}

	// 2. Inisialisasi Blackboard
	// Kita pakai UseBlackboard() agar lebih aman, dia return pointer BB component
	UBlackboardComponent* MyBlackboard = nullptr;
	if (UseBlackboard(BlackboardDataAsset, MyBlackboard))
	{
		UE_LOG(LogTemp, Warning, TEXT("Boss AI: Blackboard Initialized Successfully."));

		// 3. Jalankan Behavior Tree
		RunBehaviorTree(BehaviorTreeAsset);
		UE_LOG(LogTemp, Warning, TEXT("Boss AI: Behavior Tree Started."));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Boss AI: Failed to initialize Blackboard."));
	}
}