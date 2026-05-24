FROM python:3.11-slim

WORKDIR /opt

# Install Docker CLI (for docker ps commands)
RUN apt-get update && apt-get install -y \
    curl \
    && curl -fsSL https://get.docker.com -o get-docker.sh \
    && sh get-docker.sh \
    && rm get-docker.sh

# Install Python dependencies
COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt

# Copy application
COPY app.py .

# Create directories
RUN mkdir -p /opt/config /opt/status /opt/scripts

# Set environment variables
ENV CONFIG_DIR=/opt/config
ENV STATUS_DIR=/opt/status
ENV SCRIPTS_DIR=/opt/scripts

EXPOSE 5000

CMD ["python3", "app.py"]
