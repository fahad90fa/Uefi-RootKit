FROM docker.io/library/python:3.11-slim

WORKDIR /app

RUN apt-get update && apt-get install -y \
    gcc \
    libssl-dev \
    && rm -rf /var/lib/apt/lists/*

COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt

COPY app.py .
COPY certs/ ./certs/

ENV FLASK_APP=app.py
ENV PYTHONUNBUFFERED=1

RUN useradd -m -u 1000 c2user && chown -R c2user:c2user /app
USER c2user

EXPOSE 5000

CMD ["python", "-m", "flask", "run", "--host=0.0.0.0", "--port=5000", "--cert=certs/server.crt", "--key=certs/server.key"]
