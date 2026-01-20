#ifndef THREAD_HPP_
#define THREAD_HPP_


inline void DestoryThread(std::thread *job) 
{   
    if (!job) {
        return ;
    }

    if (job->joinable()) {
        job->join();  // 等待线程结束
    }
    job = nullptr;
}




#endif