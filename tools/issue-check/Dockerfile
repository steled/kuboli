# The locked-in container for tools/issue-check (ADR 0028): a compiler and nothing of ours.
FROM ubuntu:26.04@sha256:2431ef40ba297198424288808116592542a461063c4abe97e2bbe048582b8d49
RUN apt-get update -qq && apt-get install -y -qq --no-install-recommends cmake ninja-build gcc g++ libsdl2-dev zlib1g-dev >/dev/null && rm -rf /var/lib/apt/lists/*
COPY run.sh /run.sh
USER 65534:65534
CMD ["bash", "/run.sh"]
