# The locked-in container for tools/issue-check (ADR 0028): a compiler and nothing of ours.
FROM ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd
RUN apt-get update -qq && apt-get install -y -qq --no-install-recommends cmake ninja-build gcc g++ libsdl2-dev zlib1g-dev >/dev/null && rm -rf /var/lib/apt/lists/*
COPY run.sh /run.sh
USER 65534:65534
CMD ["bash", "/run.sh"]
