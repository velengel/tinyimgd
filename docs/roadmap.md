# tinyimgd 学習ロードマップ（画像配信サーバ版）

目的:
- 学習目的（「OS自作入門」「Binary Hacks Rebooted」）を維持しつつ、実際に使える画像配信サーバへ段階的に育てる。
- 30分ごとに「1機能の達成感 + 1つの低レイヤ学び」を得る。

現状 (2026-03-22):
- `server.c` は `image.jpg` を返す最小実装。
- HTTPパース、キャッシュ制御、Range、変換、監視、テストは未整備。

## 開発ルール（毎スプリント共通）
- 1スプリント = 30分（実装25分 + 記録5分）。
- 毎回残すもの:
  - 変更差分（`git diff`）
  - 動作確認コマンドと結果
  - 学びメモ3行

---

## Phase 1: まず壊れないHTTP基盤

### Sprint 1: エラーハンドリングと再起動性
実装:
- 全syscallの戻り値チェック（`socket/bind/listen/accept/read/write/open/fstat`）。
- `SO_REUSEADDR` 設定。
- `SIGPIPE` 無効化。

完了条件:
- 異常時に原因がログへ出る。
- 連続再起動でポート問題が減る。

学び:
- `errno` とプロセス境界の失敗モード。

### Sprint 2: HTTP先頭行の解析
実装:
- `GET /path HTTP/1.1` の解析。
- `400`（不正）, `405`（メソッド不正）実装。

完了条件:
- `curl -v` で 200/400/405 を再現できる。

学び:
- テキストプロトコルをバイト列として安全に扱う基礎。

### Sprint 3: ルーティングとMIME
実装:
- `/` と `/images/<name>` を解決。
- 拡張子から `Content-Type` を返す（jpg/png/webp/avif/html/css/js）。

完了条件:
- 複数画像ファイルを正しいMIMEで配信できる。

学び:
- URL -> ファイルパス -> レスポンスヘッダの接続。

### Sprint 4: セキュアなパス解決
実装:
- ドキュメントルート固定（例: `./public`）。
- `..` や不正パスの拒否。
- 未存在ファイルの `404`。

完了条件:
- パストラバーサル入力が必ず拒否される。

学び:
- OS APIに渡す前の入力検証。

---

## Phase 2: 画像配信サーバとして必須のHTTP機能

### Sprint 5: `HEAD` 対応
実装:
- `HEAD` で本文なし、ヘッダのみ返す。

完了条件:
- `curl -I` が `GET` と整合するメタデータを返す。

学び:
- 「表現のメタ情報」と「実体」の分離。

### Sprint 6: キャッシュヘッダ（基礎）
実装:
- `Last-Modified`, `Cache-Control` 追加。

完了条件:
- レスポンスにキャッシュ関連ヘッダが載る。

学び:
- ブラウザ/CDNが再取得を減らす仕組み。

### Sprint 7: 条件付きGET
実装:
- `If-Modified-Since` を解釈し `304 Not Modified` を返す。

完了条件:
- 同一ファイル再取得で `304` を返せる。

学び:
- I/O削減とHTTP意味論。

### Sprint 8: ETag
実装:
- `ETag` 生成（例: inode+size+mtime由来）。
- `If-None-Match` で `304`。

完了条件:
- `ETag` ベースの再検証が動く。

学び:
- 弱い整合性と実用的再検証。

### Sprint 9: Range（部分配信）
実装:
- 単一Rangeのみ対応（`bytes=start-end`）。
- `206 Partial Content`, `Content-Range`。

完了条件:
- `curl -r` で部分取得できる。

学び:
- 大容量配信での再開・シーク。

---

## Phase 3: 画像サーバらしい価値を追加

### Sprint 10: クエリパラメータ解析
実装:
- `w`, `h`, `fit`, `q`, `fmt` を解析（まだ変換はしない）。
- 不正値は `400`。

完了条件:
- パラメータが構造体に正しく入る。

学び:
- 外部入力を仕様に落とす設計。

### Sprint 11: 最小画像変換（リサイズ1種類）
実装:
- まず1種類（例: `w` のみ）を実装。
- 変換失敗時は `422` など明確な失敗コード。

完了条件:
- 変換結果画像が取得できる。

学び:
- CPUコストとI/Oコストの違い。

### Sprint 12: 形式変換
実装:
- `fmt=jpeg|webp|avif` のうち2種類以上を対応。
- 変換後の `Content-Type` 整合。

完了条件:
- 同一入力から複数形式を返せる。

学び:
- 画像形式の圧縮特性と互換性。

### Sprint 13: EXIF向き補正
実装:
- EXIF orientation を解釈して自動回転。

完了条件:
- スマホ写真の向き崩れが解消。

学び:
- バイナリメタデータと表示結果の関係。

---

## Phase 4: 運用できる品質へ

### Sprint 14: ログとメトリクス
実装:
- アクセスログ（method/path/status/bytes/latency）。
- 簡易メトリクス（リクエスト数、変換時間、エラー率）。

完了条件:
- 遅いリクエストを識別できる。

学び:
- 観測可能性が最適化前提になる理由。

### Sprint 15: キャッシュ（メモリ）
実装:
- 変換結果をキー（path+params）でメモリキャッシュ。
- TTLまたはLRUのどちらかを導入。

完了条件:
- 同一変換の再リクエストが高速化。

学び:
- CPU節約とメモリ使用のトレードオフ。

### Sprint 16: 負荷計測と1改善
実装:
- `ab/wrk/hey` で10秒計測（Before/After）。
- 1改善（バッファサイズ、write戦略、キャッシュ調整）を適用。

完了条件:
- 数字で改善を説明できる。

学び:
- 推測ではなく計測ベースで進める習慣。

---

## 4週間サンプル（1日2スプリント想定）
- Week 1: Sprint 1-8（HTTP基盤 + キャッシュ再検証）
- Week 2: Sprint 9-13（画像配信の価値機能）
- Week 3: Sprint 14-16（運用品質 + 性能）
- Week 4: 予備枠（テスト拡充、コード分割、未達スプリント回収）

## ふりかえりテンプレ
- 今日の差分:
- 動作確認コマンド:
- 成果（1行）:
- 学び（低レイヤ観点3行）:
- 次スプリントの最小ゴール:

## 補助コマンド例
```bash
gcc -Wall -Wextra -O2 server.c -o imgsrv
./imgsrv
curl -v http://localhost:8080/images/image.jpg
curl -I http://localhost:8080/images/image.jpg
curl -r 0-99 -v http://localhost:8080/images/image.jpg
```

```bash
# macOS: dtruss, Linux: strace
# dtruss -p <pid>
# strace -f ./imgsrv
```
