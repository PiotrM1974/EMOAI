import test from "node:test";
import assert from "node:assert/strict";
import { Conversation } from "../simulator/public/conversation.mjs";

test("Realtime conversation awaits weather tool output before resuming the model", async () => {
  const sent = [];
  const conversation = new Conversation({
    onState() {},
    onCaption() {},
    onUsage() {},
    onError() {},
    onAction: async () => {
      await Promise.resolve();
      return { ok: true, condition: "rain", temperatureC: 6 };
    }
  });
  conversation.channel = { readyState: "open", send: value => sent.push(JSON.parse(value)) };
  await conversation.handleEvent(JSON.stringify({ type: "response.done", response: { output: [
    { type: "function_call", name: "get_weather", arguments: '{"location":"Warszawa"}', call_id: "call-weather" }
  ] } }), 0);
  assert.deepEqual(JSON.parse(sent[0].item.output), { ok: true, condition: "rain", temperatureC: 6 });
  assert.equal(sent[1].type, "response.create");
});

