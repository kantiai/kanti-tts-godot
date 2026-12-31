class_name KantiSay
extends AudioStreamPlayer

signal loudness(level: float)
signal failed(code: Error)
const SAMPLE_RATE := 24000
const SEED := 0x5eed1234
static var _gate := Mutex.new()
var _lines: Array[PackedByteArray] = []
var _offset := 0
var _tail := 0.0

class Render:
	var data := PackedByteArray()
	var callback: Callable
	var result := -1
	var chunk := PackedByteArray()
	func receive(bytes: PackedByteArray) -> void:
		if callback.is_valid():
			chunk.append_array(bytes)
			if chunk.size() >= 7680:
				callback.call_deferred(chunk)
				chunk = PackedByteArray()
		else:
			data.append_array(bytes)
	func run(text: String, seed: int) -> int:
		KantiSay._gate.lock()
		result = KantiCore.render(text, seed, receive)
		if chunk.size() and callback.is_valid():
			callback.call_deferred(chunk)
		KantiSay._gate.unlock()
		return result

func _render(text: String, seed: int, job: Render) -> Error:
	if text.strip_edges().is_empty() or seed < 0 or seed > 0xffffffff:
		failed.emit(ERR_INVALID_PARAMETER)
		return ERR_INVALID_PARAMETER
	var task := WorkerThreadPool.add_task(job.run.bind(text, seed))
	while not WorkerThreadPool.is_task_completed(task):
		await get_tree().process_frame
	WorkerThreadPool.wait_for_task_completion(task)
	if job.result != 0:
		failed.emit(ERR_INVALID_DATA)
		return ERR_INVALID_DATA
	return OK

func say(text: String, seed := SEED) -> PackedByteArray:
	var job := Render.new()
	if await _render(text, seed, job) != OK:
		return PackedByteArray()
	if job.data.is_empty():
		failed.emit(ERR_INVALID_DATA)
	return job.data

func stream_samples(text: String, on_samples: Callable, seed := SEED) -> Error:
	if not on_samples.is_valid():
		failed.emit(ERR_INVALID_PARAMETER)
		return ERR_INVALID_PARAMETER
	var job := Render.new()
	job.callback = on_samples
	var status := await _render(text, seed, job)
	# Deliver the final deferred block before the caller resumes.
	if status == OK:
		await get_tree().process_frame
	return status

func speak(text: String, seed := SEED) -> void:
	await stream_samples(text, _enqueue, seed)

func _enqueue(bytes: PackedByteArray) -> void:
	_lines.append(bytes)
	if not playing:
		var generator := AudioStreamGenerator.new()
		generator.mix_rate = SAMPLE_RATE
		generator.buffer_length = 0.12
		stream = generator
		play()

func _process(delta: float) -> void:
	if not playing:
		return
	var output := get_stream_playback() as AudioStreamGeneratorPlayback
	if output == null:
		return
	var available := output.get_frames_available()
	var power := 0.0
	var count := 0
	while count < available and not _lines.is_empty():
		var line := _lines[0]
		var sample := line.decode_s16(_offset) / 32768.0
		output.push_frame(Vector2(sample, sample))
		power += sample * sample
		count += 1
		_offset += 2
		if _offset == line.size():
			_lines.pop_front()
			_offset = 0
	if count:
		_tail = 0.15
		loudness.emit(minf(1.0, 6.0 * sqrt(power / count)))
	else:
		_tail -= delta
		if _tail <= 0:
			stop()
			loudness.emit(0)
