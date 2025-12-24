#ifndef THREAD_HPP_
#define THREAD_HPP_


void DestoryThread(std::thread *job) 
{
    if (job->joinable()) {
        job->join();  // 等待线程结束
    }
    job = nullptr;
}




#endif