export class Conversation {
  constructor({ onState, onCaption, onUsage, onError, onAction }) { Object.assign(this, { onState, onCaption, onUsage, onError, onAction }); this.generation = 0; this.peer = null; this.channel = null; this.stream = null; this.audio = null; this.answering = false; }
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
      if (generation === this.generation) this.onState(microphone ? "listening" : "idle");
      return true;
    } catch (error) {
      if (generation === this.generation) { this.onError(error.message); this.close(); }
      throw error;
    }
  }
  async handleEvent(raw, generation) {
    if (generation !== this.generation) return;
    let event;
    try { event = JSON.parse(raw); } catch { return; }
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
      } else this.onState("idle");
    }
    if (event.type === "error") this.onError(event.error?.message ?? "Błąd połączenia API");
  }
  startTurn() {
    if (this.answering) this.stopAnswer();
    if (!this.stream) throw new Error("Połącz rozmowę z mikrofonem przed rozpoczęciem tury.");
    this.stream.getAudioTracks().forEach(track => { track.enabled = true; });
    this.onState("listening");
  }
  async endTurn() {
    if (!this.stream || !this.channel || this.channel.readyState !== "open") return;
    this.stream.getAudioTracks().forEach(track => { track.enabled = false; });
    this.answering = true;
    this.channel.send(JSON.stringify({ type: "input_audio_buffer.commit" }));
    this.channel.send(JSON.stringify({ type: "response.create", response: { output_modalities: ["audio"] } }));
    this.onState("thinking");
  }
  sendText(text) {
    if (!this.channel || this.channel.readyState !== "open") throw new Error("Najpierw włącz rozmowę OpenAI.");
    this.channel.send(JSON.stringify({ type: "conversation.item.create", item: { type: "message", role: "user", content: [{ type: "input_text", text }] } }));
    this.answering = true;
    this.channel.send(JSON.stringify({ type: "response.create", response: { output_modalities: ["audio"] } }));
  }
  speakUnprompted(text) {
    if (!this.channel || this.channel.readyState !== "open") throw new Error("Połączenie OpenAI jest niedostępne.");
    this.answering = true;
    this.channel.send(JSON.stringify({ type: "response.create", response: { output_modalities: ["audio"], tool_choice: "none", instructions: text } }));
  }
  stopAnswer() {
    if (this.channel?.readyState === "open") this.channel.send(JSON.stringify({ type: "response.cancel" }));
    this.answering = false; this.onState(this.stream ? "listening" : "idle");
  }
  close() {
    this.generation++;
    this.stream?.getTracks().forEach(track => track.stop()); this.stream = null;
    this.channel?.close(); this.channel = null;
    this.peer?.close(); this.peer = null;
    this.audio?.pause(); this.audio = null;
    this.answering = false;
  }
}

