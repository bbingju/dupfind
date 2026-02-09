# dupfind (Duplicated Finder)

파일 시스템 여러 곳에 존재하는 같은 파일을 찾는 CLI 명령어.

## 개발환경

- Build System: CMake
- Unit Test: CMocka
- Programming Language: C11
- 의존성: OpenSSL (SHA-256)

## 빌드 및 테스트

```bash
mkdir -p build && cd build && cmake .. && make
ctest --output-on-failure
```

## 기본적인 동작방식

인자로 주어진 path를 base로 그 아래에 있는 파일 중 file size → SHA-256 해시 비교를 통해 동일한 파일의 목록을 출력.

## 주요 기능

- **기본 모드**: 해시 그룹 단위로 중복 파일 출력
- **디렉토리 모드** (`-d`): 디렉토리 쌍 단위로 중복 그룹화
- **인터랙티브 모드** (`-i`): 중복 파일을 하나씩 확인하며 삭제할 파일 선택
- **JSON 출력** (`-j`): 결과를 JSON 형식으로 출력

## 프로젝트 구조

- `src/walker.c` — nftw로 파일 수집 (FTW_PHYS, symlink 무시)
- `src/grouper.c` — file size → SHA-256 두 단계로 중복 탐지
- `src/dirgroup.c` — 디렉토리 쌍 기준 그룹화
- `src/output.c` — 텍스트/JSON 출력
- `src/interactive.c` — 인터랙티브 삭제 모드 (FILE *in/out 파라미터로 테스트 가능)
- `src/args.c` — CLI 인자 파싱
- `src/dynarray.c` — 범용 동적 배열

## 설계 결정사항

- `_XOPEN_SOURCE=700 _DEFAULT_SOURCE` — nftw + mkdtemp 사용을 위해 필요 (C11 strict 모드)
- nftw 콜백 컨텍스트는 static file-scope 변수 사용 (단일 스레드)
- JSON 출력은 fprintf로 직접 생성 (외부 라이브러리 없음)
- interactive 모듈은 stdin/stdout 대신 FILE* 파라미터를 받아 fmemopen/open_memstream으로 테스트 가능
