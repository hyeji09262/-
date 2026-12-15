# 새 퀘스트용 보스 2종 · 일반 몹 6종

이번 요청을 위한 신규 디자인입니다. 기존 메인 퀘스트에 자동 연결하지 않았습니다.

| 파일 ID | 구분 | 컨셉 / 전용 동작 |
|---|---|---|
| NightmareCarousel_Boss | 놀이공원 보스 | 악몽의 회전목마. 말 3마리와 회전부, 줄무늬 천막. Carousel_Spin, Nightmare_Pulse, Summon |
| ObsidianGolem_Boss | 범용 보스 | 검은 수정 골렘. Ground_Slam, Crystal_Burst, Guard |
| BalloonImp | 놀이공원 몹 | 풍선 임프. Air_Puff |
| TicketMimic | 놀이공원 몹 | 티켓 미믹. Ticket_Bite |
| ClockworkPuppet | 놀이공원 몹 | 태엽 인형. Windup_Strike |
| CrystalBeetle | 범용 몹 | 수정 딱정벌레. Shell_Guard |
| ShadowHound | 범용 몹 | 그림자 사냥개. Pounce |
| RuneWisp | 범용 몹 | 룬 도깨비. Rune_Bolt |

각 .blend 파일에서 파일명과 같은 Collection을 Append합니다. 메시와 Armature는 독립 파일 안에 있습니다. 30fps, Z 높이, 정면 -Y. 각 보스 15개, 일반 몹 13개 클립입니다. 공통 12개는 Idle, Walk, Run, Jump_Start, Jump_Air, Jump_Land, Turn_Left_90, Turn_Right_90, Turn_Neutral, Attack, Hit, Death입니다.

NLA 트랙은 보관을 위해 음소거되어 있습니다. 하나의 트랙을 활성화하거나 Action Editor에서 선택하세요. 회전목마와 룬 도깨비는 rotor 뼈로 회전합니다. 비행체의 Walk/Run은 이동 중 부유 동작 용도로 사용합니다.

이동은 제자리이며 점프에는 root Z, 회전에는 root yaw가 포함됩니다. 걷기↔달리기 위상을 맞춰 0.2초 블렌딩, 공격→대기는 0.15~0.25초 블렌딩을 시작값으로 사용하세요. Death는 축소·기울기 형태의 소멸 동작입니다.

가중치와 모든 클립 시작/중간/끝 뼈 행렬을 검사했습니다. 개별 기본 자세와 전체 이미지를 렌더링했습니다. 게임 내 연속 재생, 충돌, 발 미끄러짐은 별도 확인이 필요합니다. 파동·폭발·투사체·소환 이펙트와 AI, 피해 판정은 포함하지 않습니다.

개별 PNG와 NewQuest_8_Overview.png는 ../previews 폴더에 저장합니다. 상세 클립 목록은 NewQuest_Pack.json입니다.
