export class Conversation {
  constructor({ onState, onCaption, onUsage, onError, onAction, onSessionEnd }) { Object.assign(this, { onState, onCaption, onUsage, onError, onAction, onSessionEnd }); this.generation = 0; this.peer = null; this.channel = null; this.stream = null; this.audio = null; this.answering = false; this.followUpTimer = null; this.continuousListening = false; }
  async connect({ microphone = false } = {}) {
    const generation = ++this.generation;
    this.onState("thinking");
    try {
      this.peer = new RTCPeerConnection();
      this.audio = new Audio(); this.audio.autoplay = true;
      this.peer.ontrack = event => { if (generation === this.generation) this.audio.srcObject = event.streams[0]; };
      this.channel = this.peer.createDataChannel("oai-events");
      this.channel.onmessage = event => this.handleEvent(event.data, generation);
      if (microphone) {
        this.stream = await navigator.mediaDevices.getUserMedia({ audio: true });
        if (generation !== this.generation) { this.stream.getTracks().forEach(track => track.stop()); return; }
        for (const track of this.stream.getTracks()) this.peer.addTrack(track, this.stream);
      } else {
        this.peer.addTransceiver("audio", { direction: "recvonly" });
      }
      const offer = await this.peer.createOffer();
      await this.peer.setLocalDescription(offer);
      const response = await fetch("/api/realtime/session", { method: "POST", headers: { "Content-Type": "application/sdp" }, body: offer.sdp });
      if (!response.ok) { const data = await response.json(); throw new Error(data.message ?? "Nie udało się połączyć z OpenAI"); }
      const sdp = await response.text();
      if (generation !== this.generation) return;
      await this.peer.setRemoteDescription({ type: "answer", sdp });
      await new Promise((resolve, reject) => {
        if (this.channel.readyState === "open") return resolve();
        this.channel.onopen = resolve;
        this.channel.onerror = () => reject(new Error("Nie udało się otworzyć kanału rozmowy"));
        setTimeout(() => reject(new Error("Przekroczono czas łączenia")), 10_000);
      });
      if (generation === this.generation) { this.continuousListening = microphone; this.onState(microphone ? "listening" : "idle"); }
      return true;
    } catch (error) {
      if (generation === this.generation) { this.onError(error.message); this.close(); }
      throw error;
    }
  }
  async startListeningSession() {
    if (this.continuousListening && this.channel?.readyState === "open") return true;
    if (this.peer || this.channel || this.stream) this.close();
    return this.connect({ microphone: true });
  }
  stopListeningSession() { this.close(); this.onState("idle"); }
  async handleEvent(raw, generation) {
    if (generation !== this.generation) return;
    let event;
    try { event = JSON.parse(raw); } catch { return; }
    if (event.type === "input_audio_buffer.speech_started" && this.continuousListening) {
      clearTimeout(this.followUpTimer); this.followUpTimer = null;
      if (!this.answering) this.onState("listening");
    }
    if (event.type === "input_audio_buffer.speech_stopped" && this.continuousListening && !this.answering && this.channel?.readyState === "open") {
      clearTimeout(this.followUpTimer); this.followUpTimer = null;
      this.setMicrophoneEnabled(false);
      this.answering = true; this.onState("thinking");
      this.channel.send(JSON.stringify({ type: "response.create", response: { output_modalities: ["audio"] } }));
    }
    if (["response.audio.delta", "response.output_audio.delta"].includes(event.type)) this.onState("speaking");
    if (["response.audio_transcript.delta", "response.output_audio_transcript.delta", "response.output_text.delta"].includes(event.type)) this.onCaption(event.delta ?? "", true);
    if (["response.audio_transcript.done", "response.output_audio_transcript.done", "response.output_text.done"].includes(event.type)) this.onCaption(event.transcript ?? event.text ?? "", false);
    if (["response.done", "response.canceled"].includes(event.type)) {
      if (event.response?.usage) this.onUsage(event.response.usage);
      const calls = event.type === "response.done" ? (event.response?.output ?? []).filter(item => item.type === "function_call") : [];
      this.answering = false;
      if (calls.length && this.channel?.readyState === "open") {
        for (const call of calls) {
          let output;
          try { output = await this.onAction(call.name, call.arguments, call.call_id); }
          catch (error) { output = { ok: false, error: error.message }; }
          if (generation !== this.generation || this.channel?.readyState !== "open") return;
          this.channel.send(JSON.stringify({ type: "conversation.item.create", item: { type: "function_call_output", call_id: call.call_id, output: JSON.stringify(output) } }));
        }
        this.answering = true; this.onState("thinking");
        this.channel.send(JSON.stringify({ type: "response.create", response: { output_modalities: ["audio"] } }));
      } else if (this.continuousListening && event.type === "response.done") {
        this.setMicrophoneEnabled(true);
        this.onState("listening");
        clearTimeout(this.followUpTimer);
        this.followUpTimer = setTimeout(() => {
          this.followUpTimer = null;
          if (!this.continuousListening || generation !== this.generation) return;
          this.close(); this.onState("idle"); this.onSessionEnd?.();
        }, 10_000);
      } else if (this.continuousListening) {
        this.setMicrophoneEnabled(true);
        this.onState("listening");
      } else if (!this.continuousListening) this.onState("idle");
    }
    if (event.type === "error") this.onError(event.error?.message ?? "Błąd połączenia API");
  }
  setMicrophoneEnabled(enabled) { this.stream?.getAudioTracks().forEach(track => { track.enabled = enabled; }); }
  sendText(text) {
    if (!this.channel || this.channel.readyState !== "open") throw new Error("Najpierw włącz rozmowę OpenAI.");
    this.channel.send(JSON.stringify({ type: "conversation.item.create", item: { type: "message", role: "user", content: [{ type: "input_text", text }] } }));
    if (this.continuousListening) this.setMicrophoneEnabled(false);
    this.answering = true;
    this.channel.send(JSON.stringify({ type: "response.create", response: { output_modalities: ["audio"] } }));
  }
  speakUnprompted(text) {
    if (!this.channel || this.channel.readyState !== "open") throw new Error("Połączenie OpenAI jest niedostępne.");
    if (this.continuousListening) this.setMicrophoneEnabled(false);
    this.answering = true;
    this.channel.send(JSON.stringify({ type: "response.create", response: { output_modalities: ["audio"], tool_choice: "none", instructions: text } }));
  }
  stopAnswer() {
    if (this.channel?.readyState === "open") this.channel.send(JSON.stringify({ type: "response.cancel" }));
    this.answering = false; this.onState(this.stream ? "listening" : "idle");
  }
  close() {
    clearTimeout(this.followUpTimer); this.followUpTimer = null; this.continuousListening = false;
    this.generation++;
    this.stream?.getTracks().forEach(track => track.stop()); this.stream = null;
    this.channel?.close(); this.channel = null;
    this.peer?.close(); this.peer = null;
    this.audio?.pause(); this.audio = null;
    this.answering = false;
  }
}

