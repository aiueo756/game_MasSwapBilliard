#include "GameUtil.h"

#include <algorithm>

//true : 衝突している
//false :　衝突していない
bool detectCircleCollision(const Circle& c1, const Circle& c2)
{
	//2つの円の中心座標をつないだベクトルを求める
	Vector2d d = c2.pos - c1.pos;

	//衝突判定の基準となる距離を出す
	float th = c1.radius + c2.radius;

	//2つの円の中心座標距離の2乗を求める
	//※計算コストの高いルートを避けるために2乗している
	float disSq = lengthSq(d);

	//衝突基準である距離よりも中心座標距離の方が短いと衝突している
	if (disSq < th * th)
	{
		return true;
	}
	else
	
	return false;
}

//true : 衝突している
//false : 衝突していない
bool detectPointToCircleCollision(const Vector2d& p, const Circle& c)
{
	//円の中心座標とある座標のベクトルを求める
	Vector2d d = p - c.pos;

	//求めたベクトルから出した距離が円の半径よりも短いと衝突している
	if (lengthSq(d) <= c.radius * c.radius) return true;

	return false;
}

//true : 衝突している
//false : 衝突していない
bool detectPointToBoxCollision(const Vector2d& p, const Box& box)
{
	//矩形の左上座標を求める
	Vector2d p1 = box.pos;

	//矩形の右下座標を求める
	Vector2d p2 = Vector2d(box.pos.x + box.width, box.pos.y + box.height);
	
	//点が矩形の外側にあるかを調べる
	//点が矩形よりも左側にある
	if (p.x < p1.x) return false;
	//点が矩形よりも右側にある
	if (p.x > p2.x) return false;
	//点が矩形よりも上側にある
	if (p.y < p1.y) return false;
	//点が矩形よりも下側にある
	if (p.y > p2.y) return false;

	//点が矩形の内側にある
	return true;
}

//true : 衝突している
//false : 衝突していない
bool detectCircleToSegmentCollision(const Circle& c, const Segment& seg)
{
	//線分のベクトルを求める
	Vector2d p = seg.end - seg.start;
	
	//線分の始点から円の中心座標へ向かうベクトル
	Vector2d q = c.pos - seg.start;

	//外積の大きさは平行四辺形の面積になることを利用し、
	//面積を底辺で割ることで高さ（点から直線までの距離）が求まる
	float d = std::abs(cross(p, q) / length(p));

	//求めた高さが円の半径よりも大きいなら、かすりもしていない
	if (d > c.radius) return false;
	
	//線分の終点から円の中心座標へ向かうベクトル
	Vector2d w = c.pos - seg.end;

	//内積を使って、2つのベクトルのなす角を求める
	//dot(p,q) : 線分の始点から見て、円が線分の前にいるか（前なら+）
	//dot(-p,w) : 線分の終点から見て、円が線分の後ろにいるか（後ろなら+）
	float t = dot(p, q) * dot(-1.0f * p, w);

	//線分の始点と終点間に円の中心座標があると、衝突している
	if (t >= 0.0f) return true;

	//線分の先端が円に衝突しているか確認する
	//計算コストを小さくするために、円の半径を2乗する
	float csq = c.radius * c.radius;

	//線分の始点と終点から円の中心座標へ向かうベクトルの長さが
	//円の半径よりも小さいとき衝突している
	if (lengthSq(q) <= csq) return true;
	if (lengthSq(w) <= csq) return true;

	return false;
}

//重なり面積を基準円の面積で割った割合を返す
float detectCircleOverlapPercent(const Circle& c1, const Circle& c2, bool baseOnSmaller)
{
	float r1 = c1.radius;
	float r2 = c2.radius;

	//ラジアンが0以下だと円として存在できないため0.0fを返す
	if (r1 <= 0.0f || r2 <= 0.0f) return 0.0f;

	//中心間距離の2乗と距離
	float dx = c2.pos.x - c1.pos.x;
	float dy = c2.pos.y - c1.pos.y;
	float distSq = dx * dx + dy * dy;
	float dist = std::sqrt(distSq);

	//完全に離れている（または接しているだけ）
	if (dist >= r1 + r2)
	{
		return 0.0f;
	}

	float overlapArea = 0.0f;

	//一方が他方を完全に内包している
	if (dist <= std::abs(r1 - r2))
	{
		float minR = (std::min)(r1, r2);
		overlapArea = static_cast<float>(PI) * minR * minR;
	}
	//部分的に交差している
	else
	{
		//余弦定理に基づく中心角の計算（クランプして安全対策）
		float cosAlpha = (distSq + r1 * r1 - r2 * r2) / (2.0f * dist * r1);
		float cosBeta = (distSq + r2 * r2 - r1 * r1) / (2.0f * dist * r2);
		cosAlpha = std::clamp(cosAlpha, -1.0f, 1.0f);
		cosBeta = std::clamp(cosBeta, -1.0f, 1.0f);

		//半角
		float alpha = std::acos(cosAlpha); 
		float beta = std::acos(cosBeta);

		//扇形面積 - 三角形面積 の合計
		float term1 = r1 * r1 * alpha - r1 * r1 * std::sin(alpha) * cosAlpha;
		float term2 = r2 * r2 * beta - r2 * r2 * std::sin(beta) * cosBeta;

		overlapArea = term1 + term2;
	}

	//基準円の半径を決定（小さい方の円を基準にするかどうか）
	float baseRadius = baseOnSmaller ? (std::min)(r1, r2) : r1;

	//基準円の面積を計算
	float baseArea = static_cast<float>(PI) * baseRadius * baseRadius;

	//基準円の面積が0以下だと円として存在できないため0.0fを返す
	if (baseArea <= 0.0f) return 0.0f;

	//重なり面積を基準円の面積で割って、0.0f～1.0fにクランプして返す
	return std::clamp(overlapArea / baseArea, 0.0f, 1.0f);
}

//true : 衝突している
//false : 衝突していない
bool intersectRayCircle(
	const Vector2d& rayOrigin, 
	const Vector2d& rayDir,
	const Vector2d& circlePos, 
	float combinedRadius, 
	float& outDistance
)
{
	//手球から的球へ向かうベクトル
	Vector2d toCircle = circlePos - rayOrigin;

	//レイの進行方向への正射影の長さ（手球から見て円の中心が何ピクセル前方にあるか）
	float tProj = dot(toCircle, rayDir);

	//円が手球の後方にある場合は当たらない
	if (tProj < 0.0f) return false;

	//レイの軸と円の中心との最短距離の2乗
	float d2 = (toCircle.x * toCircle.x + toCircle.y * toCircle.y) - (tProj * tProj);
	float r2 = combinedRadius * combinedRadius;

	//最短距離が半径より大きければかすりもしない
	if (d2 > r2) return false;

	//衝突位置までの距離（交点の食い込み分を引く）
	float tThick = sqrtf(r2 - d2);
	float t0 = tProj - tThick;

	//重なり始めている場合は0
	outDistance = (t0 < 0.0f) ? 0.0f : t0;
	return true;
}

//true : 衝突している
//false : 衝突していない
bool intersectRayAABB(
	const Vector2d& rayOrigin,
	const Vector2d& rayDir, 
	const Box& b, 
	float radius, 
	float& outDistance, 
	Vector2d& outNormal
)
{
	//ボール半径分広げた範囲
	float minX = b.pos.x - radius;
	float maxX = b.pos.x + b.width + radius;
	float minY = b.pos.y - radius;
	float maxY = b.pos.y + b.height + radius;

	float bestT = 999999.0f;
	Vector2d bestNormal = ZeroVec2d;

	//垂直面（レイが右に進むなら左辺、左に進むなら右辺をチェック）
	//右向き -> 左辺に衝突
	if (rayDir.x > 0.0f) 
	{
		float t = (minX - rayOrigin.x) / rayDir.x;
		if (t > 0.001f)
		{
			float hitY = rayOrigin.y + rayDir.y * t;
			if (hitY >= minY && hitY <= maxY)
			{
				bestT = t;
				bestNormal = Vector2d(-1.0f, 0.0f);
			}
		}
	}
	//左向き -> 右辺に衝突
	else if (rayDir.x < 0.0f) 
	{
		float t = (maxX - rayOrigin.x) / rayDir.x;
		if (t > 0.001f)
		{
			float hitY = rayOrigin.y + rayDir.y * t;
			if (hitY >= minY && hitY <= maxY)
			{
				bestT = t;
				bestNormal = Vector2d(1.0f, 0.0f);
			}
		}
	}

	//水平面（レイが下に進むなら上辺、上に進むなら下辺をチェック）
	//下向き -> 上辺に衝突
	if (rayDir.y > 0.0f) 
	{
		float t = (minY - rayOrigin.y) / rayDir.y;
		//垂直面より手前で当たれば更新
		if (t > 0.001f && t < bestT) 
		{
			float hitX = rayOrigin.x + rayDir.x * t;
			if (hitX >= minX && hitX <= maxX)
			{
				bestT = t;
				bestNormal = Vector2d(0.0f, -1.0f);
			}
		}
	}
	//上向き -> 下辺に衝突
	else if (rayDir.y < 0.0f) 
	{
		float t = (maxY - rayOrigin.y) / rayDir.y;
		//垂直面より手前で当たれば更新
		if (t > 0.001f && t < bestT) 
		{
			float hitX = rayOrigin.x + rayDir.x * t;
			if (hitX >= minX && hitX <= maxX)
			{
				bestT = t;
				bestNormal = Vector2d(0.0f, 1.0f);
			}
		}
	}

	// 当たりがあれば結果を書き込む
	if (bestT < 999999.0f)
	{
		outDistance = bestT;
		outNormal = bestNormal;
		return true;
	}

	return false;
}

//true : 衝突している
//false : 衝突していない
bool intersectRayRoundedBox(
	const Vector2d& rayOrigin,
	const Vector2d& rayDir,
	const Box& b, 
	float radius, 
	float& outDist, 
	Vector2d& outNormal
)
{
	float minDist = 999999.0f;
	bool hit = false;
	Vector2d bestNormal = ZeroVec2d;

	//矩形の4頂点
	Vector2d p_tl(b.pos.x, b.pos.y);
	Vector2d p_tr(b.pos.x + b.width, b.pos.y);
	Vector2d p_bl(b.pos.x, b.pos.y + b.height);
	Vector2d p_br(b.pos.x + b.width, b.pos.y + b.height);

	//4つの辺（直線部分）との判定
	//上辺
	if (rayDir.y > 0.0f) 
	{
		float t = (b.pos.y - radius - rayOrigin.y) / rayDir.y;
		if (t > -1.0f && t < minDist)
		{
			float hitX = rayOrigin.x + rayDir.x * t;
			if (hitX >= p_tl.x && hitX <= p_tr.x) 
			{
				minDist = (std::max)(0.0f, t);
				bestNormal = Vector2d(0.0f, -1.0f); 
				hit = true;
			}
		}
	}
	//下辺
	if (rayDir.y < 0.0f) 
	{
		float t = (p_bl.y + radius - rayOrigin.y) / rayDir.y;
		if (t > -1.0f && t < minDist)
		{
			float hitX = rayOrigin.x + rayDir.x * t;
			if (hitX >= p_bl.x && hitX <= p_br.x) 
			{
				minDist = (std::max)(0.0f, t);
				bestNormal = Vector2d(0.0f, 1.0f); 
				hit = true;
			}
		}
	}
	//左辺
	if (rayDir.x > 0.0f) 
	{
		float t = (b.pos.x - radius - rayOrigin.x) / rayDir.x;
		if (t > -1.0f && t < minDist)
		{
			float hitY = rayOrigin.y + rayDir.y * t;
			if (hitY >= p_tl.y && hitY <= p_bl.y) 
			{
				minDist = (std::max)(0.0f, t);
				bestNormal = Vector2d(-1.0f, 0.0f); 
				hit = true;
			}
		}
	}
	//右辺
	if (rayDir.x < 0.0f) 
	{
		float t = (p_tr.x + radius - rayOrigin.x) / rayDir.x;
		if (t > -1.0f && t < minDist)
		{
			float hitY = rayOrigin.y + rayDir.y * t;
			if (hitY >= p_tr.y && hitY <= p_br.y) 
			{
				minDist = (std::max)(0.0f, t);
				bestNormal = Vector2d(1.0f, 0.0f);
				hit = true;
			}
		}
	}

	//四隅の角（円弧部分）との判定
	Vector2d corners[4] = { p_tl, p_tr, p_bl, p_br };
	for (int i = 0; i < 4; ++i) 
	{
		float dist = 0.0f;
		//既存の円レイキャスト関数を流用
		if (intersectRayCircle(rayOrigin, rayDir, corners[i], radius, dist)) 
		{
			if (dist > -1.0f && dist < minDist) 
			{
				minDist = (std::max)(0.0f, dist);
				Vector2d hitPos = rayOrigin + rayDir * dist;
				bestNormal = normalize(hitPos - corners[i]);
				hit = true;
			}
		}
	}

	//衝突があった場合は距離と法線を出力
	if (hit) 
	{
		outDist = minDist;
		outNormal = bestNormal;
		return true;
	}

	return false;
}

void separateBoxToSegments(const Box& rect, Segment& left, Segment& right, Segment& top, Segment& bottom)
{
	//矩形の4頂点を求める
	Vector2d p1 = rect.pos;
	Vector2d p2 = rect.pos + Vector2d(rect.width, 0.0f);
	Vector2d p3 = rect.pos + Vector2d(0.0f, rect.height);
	Vector2d p4 = rect.pos + Vector2d(rect.width, rect.height);

	//矩形の4辺を線分として出力する
	left = Segment(p1, p3);
	right = Segment(p2, p4);
	top = Segment(p1, p2);
	bottom = Segment(p3, p4);
}

