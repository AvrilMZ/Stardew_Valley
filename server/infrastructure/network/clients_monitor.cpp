#include <memory>
#include <mutex>
#include <unordered_map>

#include "clients_monitor.h"
#include "common/queue.h"

namespace infrastructure::net
{

void ClientsMonitor::add_client_queue(
	core::PlayerId client_id, Queue<std::shared_ptr<ServerMsg> > &new_queue)
{
	std::lock_guard<std::mutex> lck(mtx);
	client_queues[client_id] = &new_queue;
}

void ClientsMonitor::remove_client_queue(core::PlayerId client_id)
{
	std::lock_guard<std::mutex> lck(mtx);
	client_queues.erase(client_id);
}

void ClientsMonitor::send_to(core::PlayerId client_id,
			     const std::shared_ptr<ServerMsg> &msg)
{
	std::lock_guard<std::mutex> lock(mtx);
	auto it = client_queues.find(client_id);
	if (it != client_queues.end()) {
		it->second->push(msg);
	}
}

void ClientsMonitor::broadcast(const std::shared_ptr<ServerMsg> &msg)
{
	std::lock_guard<std::mutex> lock(mtx);
	for (auto &entry : client_queues) {
		entry.second->push(msg);
	}
}

void ClientsMonitor::broadcast_except(core::PlayerId excluded_id,
				      const std::shared_ptr<ServerMsg> &msg)
{
	std::lock_guard<std::mutex> lock(mtx);
	for (auto &entry : client_queues) {
		if (entry.first == excluded_id) {
			continue;
		}
		entry.second->push(msg);
	}
}

} // namespace infrastructure::net
